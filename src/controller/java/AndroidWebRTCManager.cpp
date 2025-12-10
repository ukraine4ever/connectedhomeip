#include "AndroidWebRTCManager.h"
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

    mServerCluster.Create(endpoint, mDelegate);
    
    CHIP_ERROR err = app::CodegenDataModelProvider::Instance().Registry().Register(mServerCluster.Registration());
    if (err != CHIP_NO_ERROR)
    {
        ChipLogError(Controller, "Failed to register WebRTC server cluster: %" CHIP_ERROR_FORMAT, err.Format());
        mServerCluster.Destroy();
        return err;
    }

    mIsRegistered = true;
    ChipLogProgress(Controller, "WebRTC server cluster registered on endpoint %u", endpoint);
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

} // namespace Controller
} // namespace chip
