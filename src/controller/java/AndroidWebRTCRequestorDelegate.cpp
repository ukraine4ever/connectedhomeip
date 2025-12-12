#include "AndroidWebRTCRequestorDelegate.h"
#include <lib/support/logging/CHIPLogging.h>

namespace chip {
namespace Controller {

void AndroidWebRTCRequestorDelegate::Init(JavaVM * javaVM)
{
    mJavaVM = javaVM;
    ChipLogProgress(Controller, "AndroidWebRTCRequestorDelegate initialized");
}

void AndroidWebRTCRequestorDelegate::SetCallback(JNIEnv * env, jobject callback)
{
    if (mCallback != nullptr)
    {
        env->DeleteGlobalRef(mCallback);
    }
    mCallback = callback ? env->NewGlobalRef(callback) : nullptr;
    ChipLogProgress(Controller, "WebRTC callback %s", callback ? "registered" : "cleared");
}

CHIP_ERROR AndroidWebRTCRequestorDelegate::HandleOffer(uint16_t sessionId, const OfferArgs & args)
{
    ChipLogProgress(Controller, "🔵 HandleOffer called for session %d", sessionId);
    
    if (mCallback == nullptr || mJavaVM == nullptr)
    {
        ChipLogError(Controller, "Cannot handle offer: callback not set");
        return CHIP_ERROR_INCORRECT_STATE;
    }

    JNIEnv * env      = nullptr;
    bool attached     = false;
    jint result       = mJavaVM->GetEnv((void **) &env, JNI_VERSION_1_6);
    
    if (result == JNI_EDETACHED)
    {
        result   = mJavaVM->AttachCurrentThread(&env, nullptr);
        attached = (result == JNI_OK);
    }

    if (env == nullptr)
    {
        ChipLogError(Controller, "Failed to get JNI environment");
        return CHIP_ERROR_INTERNAL;
    }

    jclass cls       = env->GetObjectClass(mCallback);
    jmethodID method = env->GetMethodID(cls, "onOffer", "(ILjava/lang/String;)V");

    if (method != nullptr)
    {
        jstring jSdp = env->NewStringUTF(args.sdp.c_str());
        env->CallVoidMethod(mCallback, method, static_cast<jint>(sessionId), jSdp);
        env->DeleteLocalRef(jSdp);
        ChipLogProgress(Controller, "Delivered WebRTC offer for session %d", sessionId);
    }
    else
    {
        ChipLogError(Controller, "onOffer method not found");
    }

    if (attached)
    {
        mJavaVM->DetachCurrentThread();
    }

    return CHIP_NO_ERROR;
}

CHIP_ERROR AndroidWebRTCRequestorDelegate::HandleAnswer(uint16_t sessionId, const std::string & sdpAnswer)
{
    ChipLogProgress(Controller, "HandleAnswer for session %d (not implemented)", sessionId);
    return CHIP_NO_ERROR;
}

CHIP_ERROR AndroidWebRTCRequestorDelegate::HandleICECandidates(
    uint16_t sessionId, const std::vector<app::Clusters::Globals::Structs::ICECandidateStruct::Type> & candidates)
{
    ChipLogProgress(Controller, "HandleICECandidates for session %d: %zu candidates", sessionId, candidates.size());
    return CHIP_NO_ERROR;
}

CHIP_ERROR AndroidWebRTCRequestorDelegate::HandleEnd(uint16_t sessionId, app::Clusters::Globals::WebRTCEndReasonEnum reasonCode)
{
    ChipLogProgress(Controller, "HandleEnd for session %d, reason: %d", sessionId, static_cast<int>(reasonCode));
    return CHIP_NO_ERROR;
}

} // namespace Controller
} // namespace chip
