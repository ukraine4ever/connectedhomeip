#pragma once

#include "AndroidWebRTCRequestorDelegate.h"
#include <app/clusters/webrtc-transport-requestor-server/webrtc-transport-requestor-cluster.h>
#include <app/server-cluster/ServerClusterInterfaceRegistry.h>
#include <jni.h>

namespace chip {
namespace Controller {

class AndroidWebRTCManager
{
public:
    static AndroidWebRTCManager & Instance();

    void Init(JavaVM * javaVM);
    CHIP_ERROR RegisterServerCluster(EndpointId endpoint);
    void UnregisterServerCluster();
    void SetCallback(JNIEnv * env, jobject callback);
    CHIP_ERROR RegisterSession(uint16_t sessionId, NodeId peerNodeId, EndpointId peerEndpointId, uint16_t videoStreamId, uint16_t audioStreamId);

private:
    AndroidWebRTCManager() = default;

    app::LazyRegisteredServerCluster<app::Clusters::WebRTCTransportRequestor::WebRTCTransportRequestorServer> mServerCluster;
    AndroidWebRTCRequestorDelegate mDelegate;
    bool mIsRegistered = false;
};

} // namespace Controller
} // namespace chip
