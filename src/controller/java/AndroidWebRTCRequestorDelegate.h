#pragma once

#include <app/clusters/webrtc-transport-requestor-server/webrtc-transport-requestor-cluster.h>
#include <jni.h>

namespace chip {
namespace Controller {

class AndroidWebRTCRequestorDelegate : public app::Clusters::WebRTCTransportRequestor::Delegate
{
public:
    void Init(JavaVM * javaVM);
    void SetCallback(JNIEnv * env, jobject callback);

    CHIP_ERROR HandleOffer(uint16_t sessionId, const OfferArgs & args) override;
    CHIP_ERROR HandleAnswer(uint16_t sessionId, const std::string & sdpAnswer) override;
    CHIP_ERROR HandleICECandidates(uint16_t sessionId,
                                   const std::vector<app::Clusters::Globals::Structs::ICECandidateStruct::Type> & candidates) override;
    CHIP_ERROR HandleEnd(uint16_t sessionId, app::Clusters::Globals::WebRTCEndReasonEnum reasonCode) override;

private:
    JavaVM * mJavaVM     = nullptr;
    jobject mCallback    = nullptr;
};

} // namespace Controller
} // namespace chip
