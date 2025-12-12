#include "AndroidWebRTCManager.h"
#include <app/ConcreteClusterPath.h>
#include <data-model-providers/codegen/CodegenDataModelProvider.h>
#include <lib/support/logging/CHIPLogging.h>

namespace chip {
namespace Controller {

AndroidWebRTCManager & AndroidWebRTCManager::Instance()
{
    static AndroidWebRTCManager instance;
    return instance;
}

void AndroidWebRTCManager::Init(JavaVM * javaVM)
{
    mDelegate.Init(javaVM);
    ChipLogProgress(Controller, "AndroidWebRTCManager initialized");
}

CHIP_ERROR AndroidWebRTCManager::RegisterServerCluster(EndpointId endpoint)
{
    if (mIsRegistered)
    {
        ChipLogError(Controller, "WebRTC server cluster already registered");
        return CHIP_ERROR_INCORRECT_STATE;
    }

    ChipLogProgress(Controller, "🔵 Creating WebRTC server cluster on endpoint %u", endpoint);
    mServerCluster.Create(endpoint, mDelegate);
    
    ChipLogProgress(Controller, "🔵 Registering with CodegenDataModelProvider registry");
    CHIP_ERROR err = app::CodegenDataModelProvider::Instance().Registry().Register(mServerCluster.Registration());
    if (err != CHIP_NO_ERROR)
    {
        ChipLogError(Controller, "🔴 Failed to register WebRTC server cluster: %" CHIP_ERROR_FORMAT, err.Format());
        mServerCluster.Destroy();
        return err;
    }

    mIsRegistered = true;
    ChipLogProgress(Controller, "🟢 WebRTC server cluster registered on endpoint %u", endpoint);
    
    // Verify registration by trying to get it back
    auto * cluster = app::CodegenDataModelProvider::Instance().Registry().Get(app::ConcreteClusterPath(endpoint, 0x554));
    if (cluster != nullptr)
    {
        ChipLogProgress(Controller, "🟢 Verification: Cluster found in registry!");
    }
    else
    {
        ChipLogError(Controller, "🔴 Verification FAILED: Cluster NOT found in registry!");
    }
    
    return CHIP_NO_ERROR;
}

void AndroidWebRTCManager::UnregisterServerCluster()
{
    if (!mIsRegistered)
    {
        return;
    }

    app::CodegenDataModelProvider::Instance().Registry().Unregister(mServerCluster.Registration().serverClusterInterface);
    mServerCluster.Destroy();
    mIsRegistered = false;
    ChipLogProgress(Controller, "WebRTC server cluster unregistered");
}

void AndroidWebRTCManager::SetCallback(JNIEnv * env, jobject callback)
{
    mDelegate.SetCallback(env, callback);
}

// JNI binding for WebRTCController.nativeSetWebRTCCallback()
extern "C" JNIEXPORT void JNICALL
Java_tech_squad_mattertest_WebRTCController_nativeSetWebRTCCallback(JNIEnv * env, jobject /* thiz */, jobject callback)
{
    chip::Controller::AndroidWebRTCManager::Instance().SetCallback(env, callback);
    ChipLogProgress(Controller, "WebRTC callback registered from Java");
}

CHIP_ERROR AndroidWebRTCManager::RegisterSession(uint16_t sessionId, NodeId peerNodeId, EndpointId peerEndpointId, uint16_t videoStreamId, uint16_t audioStreamId)
{
    if (!mIsRegistered)
    {
        ChipLogError(Controller, "Cannot register session: WebRTC cluster not registered");
        return CHIP_ERROR_INCORRECT_STATE;
    }
    
    ChipLogProgress(Controller, "🔵 Registering WebRTC session: ID=%u, peer=0x%lx, endpoint=%u", 
                    sessionId, static_cast<unsigned long>(peerNodeId), peerEndpointId);
    
    // Create session struct
    app::Clusters::Globals::Structs::WebRTCSessionStruct::Type session;
    session.id = sessionId;
    session.peerNodeID = peerNodeId;
    session.peerEndpointID = peerEndpointId;
    session.streamUsage = static_cast<app::Clusters::Globals::StreamUsageEnum>(3); // kLiveView
    session.videoStreamID = app::DataModel::MakeNullable(videoStreamId);
    if (audioStreamId != 0)
    {
        session.audioStreamID = app::DataModel::MakeNullable(audioStreamId);
    }
    // Fabric index will be set to 1 (default for commissioned devices)
    session.SetFabricIndex(1);
    
    // Insert session into cluster
    mServerCluster.Cluster().UpsertSession(session);
    
    ChipLogProgress(Controller, "🟢 Session %u registered: peerNode=0x%lx, fabric=%u", 
                    sessionId, static_cast<unsigned long>(peerNodeId), session.GetFabricIndex());
    return CHIP_NO_ERROR;
}

} // namespace Controller
} // namespace chip
