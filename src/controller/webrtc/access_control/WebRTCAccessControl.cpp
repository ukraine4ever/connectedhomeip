/**
 *    Copyright (c) 2025 Project CHIP Authors
 *
 *    Licensed under the Apache License, Version 2.0 (the "License");
 *    you may not use this file except in compliance with the License.
 *    You may obtain a copy of the License at
 *
 *        http://www.apache.org/licenses/LICENSE-2.0
 *
 *    Unless required by applicable law or agreed to in writing, software
 *    distributed under the License is distributed on an "AS IS" BASIS,
 *    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *    See the License for the specific language governing permissions and
 *    limitations under the License.
 */

#include "WebRTCAccessControl.h"

#include <access/AccessControl.h>
#include <access/Privilege.h>
#include <access/ProviderDeviceTypeResolver.h>
#include <access/RequestPath.h>
#include <access/SubjectDescriptor.h>
#include <app-common/zap-generated/ids/Clusters.h>
#include <app/InteractionModelEngine.h>
#include <lib/core/CHIPError.h>
#include <lib/core/Global.h>
#include <lib/support/logging/CHIPLogging.h>

using namespace chip;
using namespace chip::Access;
using namespace chip::app::Clusters;

namespace {

class DeviceTypeResolver : public chip::Access::DynamicProviderDeviceTypeResolver
{
public:
    DeviceTypeResolver() :
        chip::Access::DynamicProviderDeviceTypeResolver(
            [] { return chip::app::InteractionModelEngine::GetInstance()->GetDataModelProvider(); })
    {}
};

class AccessControlDelegate : public Access::AccessControl::Delegate
{
public:
    CHIP_ERROR Check(const SubjectDescriptor & subjectDescriptor, const RequestPath & requestPath,
                     Privilege requestPrivilege) override
    {
        // Allow all CASE-authenticated commands with kOperate privilege or below
        // This is safe for controller server clusters since they only receive commands from commissioned devices
        if (subjectDescriptor.authMode == AuthMode::kCase && requestPrivilege <= Privilege::kOperate)
        {
            return CHIP_NO_ERROR;
        }

        // Deny everything else
        return CHIP_ERROR_ACCESS_DENIED;
    }
};

struct ControllerAccessControl
{
    DeviceTypeResolver mDeviceTypeResolver;
    AccessControlDelegate mDelegate;
    bool mInitialized = false;

    ControllerAccessControl() = default;

    CHIP_ERROR Init(EndpointId endpointId)
    {
        if (mInitialized)
        {
            return CHIP_NO_ERROR;
        }

        CHIP_ERROR err = GetAccessControl().Init(&mDelegate, mDeviceTypeResolver);
        if (err == CHIP_NO_ERROR)
        {
            mInitialized = true;
            ChipLogProgress(AppServer, "Access control initialized successfully");
        }
        else if (err == CHIP_ERROR_INCORRECT_STATE)
        {
            ChipLogError(AppServer, "AccessControl already initialized - WebRTC commands may be blocked");
        }
        return err;
    }
};

Global<ControllerAccessControl> gControllerAccessControl;

} // anonymous namespace

namespace chip {
namespace Controller {
namespace AccessControl {

void InitAccessControlEarly()
{
    CHIP_ERROR err = gControllerAccessControl.get().Init(kInvalidEndpointId);
    if (err != CHIP_NO_ERROR)
    {
        ChipLogError(AppServer, "Failed to initialize access control early: %" CHIP_ERROR_FORMAT, err.Format());
    }
    else
    {
        ChipLogProgress(AppServer, "Access control initialized early for WebRTC");
    }
}

void InitAccessControl(EndpointId endpointId)
{
    CHIP_ERROR err = gControllerAccessControl.get().Init(endpointId);
    if (err != CHIP_NO_ERROR)
    {
        ChipLogError(AppServer, "Failed to initialize access control: %" CHIP_ERROR_FORMAT, err.Format());
    }
    else
    {
        ChipLogProgress(AppServer, "Access control initialized successfully for endpoint %u", endpointId);
    }
}

} // namespace AccessControl
} // namespace Controller
} // namespace chip
