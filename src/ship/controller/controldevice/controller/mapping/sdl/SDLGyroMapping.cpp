#include "ship/controller/controldevice/controller/mapping/sdl/SDLGyroMapping.h"
#include "ship/controller/controldevice/controller/mapping/ControllerGyroMapping.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include "ship/Context.h"

#include "ship/config/ConsoleVariable.h"
#include "ship/utils/StringHelper.h"
#include "ship/controller/controldeck/ControlDeck.h"
#ifdef __ANDROID__
#include <jni.h>
#include <SDL_system.h>
#endif

namespace Ship {
SDLGyroMapping::SDLGyroMapping(uint8_t portIndex, float sensitivity, float neutralPitch, float neutralYaw,
                               float neutralRoll)
    : ControllerInputMapping(PhysicalDeviceType::SDLGamepad),
      ControllerGyroMapping(PhysicalDeviceType::SDLGamepad, portIndex, sensitivity), mNeutralPitch(neutralPitch),
      mNeutralYaw(neutralYaw), mNeutralRoll(neutralRoll) {
}

void SDLGyroMapping::Recalibrate() {
#ifdef __ANDROID__
    float data[3] = {};
    if (!GetAndroidGyroData(data)) return;
    auto vars = Context::GetRawInstance()->GetConsoleVariables();
    const std::string key = std::string(CVAR_PREFIX_CONTROLLERS ".GyroMappings.") + GetGyroMappingId();
    const std::string source = vars->GetInteger((key + ".AndroidSource").c_str(), 0) == 1 ? ".Controller" : ".Device";
    vars->SetFloat((key + source + "NeutralPitch").c_str(), data[0]);
    vars->SetFloat((key + source + "NeutralYaw").c_str(), data[1]);
    vars->SetFloat((key + source + "NeutralRoll").c_str(), data[2]);
    return;
#endif
    for (const auto& [instanceId, gamepad] : Context::GetRawInstance()
                                                 ->GetControlDeck()
                                                 ->GetConnectedPhysicalDeviceManager()
                                                 ->GetConnectedSDLGamepadsForPort(mPortIndex)) {
        if (!SDL_GameControllerHasSensor(gamepad, SDL_SENSOR_GYRO)) {
#ifndef __ANDROID__
            continue;
#endif
        }

        // just use gyro on the first gyro supported device we find
        float gyroData[3] = {};
#ifdef __ANDROID__
        GetAndroidGyroData(gyroData);
#else
        SDL_GameControllerSetSensorEnabled(gamepad, SDL_SENSOR_GYRO, SDL_TRUE);
        SDL_GameControllerGetSensorData(gamepad, SDL_SENSOR_GYRO, gyroData, 3);
#endif

        mNeutralPitch = gyroData[0];
        mNeutralYaw = gyroData[1];
        mNeutralRoll = gyroData[2];
        return;
    }

    // if we didn't find a gyro device zero everything out
    mNeutralPitch = 0;
    mNeutralYaw = 0;
    mNeutralRoll = 0;
}

void SDLGyroMapping::UpdatePad(float& x, float& y) {
    if (Context::GetRawInstance()->GetControlDeck()->GamepadGameInputBlocked()) {
        x = 0;
        y = 0;
        return;
    }

#ifdef __ANDROID__
    ReadAndroidGyro(x, y);
    return;
#endif

    for (const auto& [instanceId, gamepad] : Context::GetRawInstance()
                                                 ->GetControlDeck()
                                                 ->GetConnectedPhysicalDeviceManager()
                                                 ->GetConnectedSDLGamepadsForPort(mPortIndex)) {
        if (!SDL_GameControllerHasSensor(gamepad, SDL_SENSOR_GYRO)) {
#ifndef __ANDROID__
            continue;
#endif
        }

        // just use gyro on the first gyro supported device we find
        float gyroData[3] = {};
#ifdef __ANDROID__
        GetAndroidGyroData(gyroData);
#else
        SDL_GameControllerSetSensorEnabled(gamepad, SDL_SENSOR_GYRO, SDL_TRUE);
        SDL_GameControllerGetSensorData(gamepad, SDL_SENSOR_GYRO, gyroData, 3);
#endif

        x = (gyroData[0] - mNeutralPitch) * mSensitivity;
        y = (gyroData[1] - mNeutralYaw) * mSensitivity;
        return;
    }

    // if we didn't find a gyro device zero everything out
    x = 0;
    y = 0;
}

std::string SDLGyroMapping::GetGyroMappingId() {
    return StringHelper::Sprintf("P%d", mPortIndex);
}

void SDLGyroMapping::SaveToConfig() {
    const std::string mappingCvarKey = CVAR_PREFIX_CONTROLLERS ".GyroMappings." + GetGyroMappingId();

    Ship::Context::GetRawInstance()->GetConsoleVariables()->SetString(
        StringHelper::Sprintf("%s.GyroMappingClass", mappingCvarKey.c_str()).c_str(), "SDLGyroMapping");
    Ship::Context::GetRawInstance()->GetConsoleVariables()->SetFloat(
        StringHelper::Sprintf("%s.Sensitivity", mappingCvarKey.c_str()).c_str(), mSensitivity);
    Ship::Context::GetRawInstance()->GetConsoleVariables()->SetFloat(
        StringHelper::Sprintf("%s.NeutralPitch", mappingCvarKey.c_str()).c_str(), mNeutralPitch);
    Ship::Context::GetRawInstance()->GetConsoleVariables()->SetFloat(
        StringHelper::Sprintf("%s.NeutralYaw", mappingCvarKey.c_str()).c_str(), mNeutralYaw);
    Ship::Context::GetRawInstance()->GetConsoleVariables()->SetFloat(
        StringHelper::Sprintf("%s.NeutralRoll", mappingCvarKey.c_str()).c_str(), mNeutralRoll);

    Ship::Context::GetRawInstance()->GetConsoleVariables()->Save();
}

void SDLGyroMapping::EraseFromConfig() {
    const std::string mappingCvarKey = CVAR_PREFIX_CONTROLLERS ".GyroMappings." + GetGyroMappingId();

    Ship::Context::GetRawInstance()->GetConsoleVariables()->ClearVariable(
        StringHelper::Sprintf("%s.GyroMappingClass", mappingCvarKey.c_str()).c_str());
    Ship::Context::GetRawInstance()->GetConsoleVariables()->ClearVariable(
        StringHelper::Sprintf("%s.Sensitivity", mappingCvarKey.c_str()).c_str());
    Ship::Context::GetRawInstance()->GetConsoleVariables()->ClearVariable(
        StringHelper::Sprintf("%s.NeutralPitch", mappingCvarKey.c_str()).c_str());
    Ship::Context::GetRawInstance()->GetConsoleVariables()->ClearVariable(
        StringHelper::Sprintf("%s.NeutralYaw", mappingCvarKey.c_str()).c_str());
    Ship::Context::GetRawInstance()->GetConsoleVariables()->ClearVariable(
        StringHelper::Sprintf("%s.NeutralRoll", mappingCvarKey.c_str()).c_str());

    Ship::Context::GetRawInstance()->GetConsoleVariables()->Save();
}

std::string SDLGyroMapping::GetPhysicalDeviceName() {
#ifdef __ANDROID__
    const std::string key = std::string(CVAR_PREFIX_CONTROLLERS ".GyroMappings.") + GetGyroMappingId();
    return Context::GetRawInstance()->GetConsoleVariables()->GetInteger((key + ".AndroidSource").c_str(), 0) == 1
               ? "Controller gyro" : "Device gyro";
#else
    return "SDL Gamepad";
#endif
}
#ifdef __ANDROID__
bool SDLGyroMapping::ReadAndroidGyro(float& pitch, float& yaw) {
    float data[3] = {};
    pitch = yaw = 0.0f;
    if (!GetAndroidGyroData(data)) return false;
    auto vars = Context::GetRawInstance()->GetConsoleVariables();
    const std::string key = std::string(CVAR_PREFIX_CONTROLLERS ".GyroMappings.") + GetGyroMappingId();
    bool controller = vars->GetInteger((key + ".AndroidSource").c_str(), 0) == 1;
    const std::string source = controller ? ".Controller" : ".Device";
    const float vertical = std::clamp(vars->GetInteger((key + source + "VerticalSensitivity").c_str(), controller ? 100 : GetSensitivityPercent()), 0, 300) / 100.0f;
    const float horizontal = std::clamp(vars->GetInteger((key + source + "HorizontalSensitivity").c_str(), controller ? 150 : GetSensitivityPercent()), 0, 300) / 100.0f;
    pitch = (data[0] - vars->GetFloat((key + source + "NeutralPitch").c_str(), controller ? 0.0f : mNeutralPitch)) * vertical;
    yaw = (data[1] - vars->GetFloat((key + source + "NeutralYaw").c_str(), controller ? 0.0f : mNeutralYaw)) * horizontal;
    return true;
}

bool SDLGyroMapping::GetAndroidGyroData(float gyroData[3]) {
    const std::string key = std::string(CVAR_PREFIX_CONTROLLERS ".GyroMappings.") + GetGyroMappingId();
    bool controller = Context::GetRawInstance()->GetConsoleVariables()->GetInteger((key + ".AndroidSource").c_str(), 0) == 1;
    if (controller) {
    for (const auto& [instanceId, gamepad] :
         Context::GetRawInstance()->GetControlDeck()->GetConnectedPhysicalDeviceManager()->GetConnectedSDLGamepadsForPort(
             mPortIndex)) {
        if (!SDL_GameControllerHasSensor(gamepad, SDL_SENSOR_GYRO)) {
            continue;
        }
        if (SDL_GameControllerSetSensorEnabled(gamepad, SDL_SENSOR_GYRO, SDL_TRUE) == 0 &&
            SDL_GameControllerGetSensorData(gamepad, SDL_SENSOR_GYRO, gyroData, 3) == 0) return true;
    }

    // Android may expose a controller's IMU as a separate sensor-only InputDevice.
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jobject activity = static_cast<jobject>(SDL_AndroidGetActivity());
    if (env && activity) {
        jclass cls = env->GetObjectClass(activity);
        jmethodID method = env->GetMethodID(cls, "getControllerGyro", "(Ljava/lang/String;)[F");
        if (env->ExceptionCheck()) env->ExceptionClear();
        bool found = false;
        if (method) {
            for (const auto& [id, pad] : Context::GetRawInstance()->GetControlDeck()
                     ->GetConnectedPhysicalDeviceManager()->GetConnectedSDLGamepadsForPort(mPortIndex)) {
                const char* name = SDL_JoystickName(SDL_GameControllerGetJoystick(pad));
                if (!name) continue;
                jstring javaName = env->NewStringUTF(name);
                auto values = static_cast<jfloatArray>(env->CallObjectMethod(activity, method, javaName));
                env->DeleteLocalRef(javaName);
                if (env->ExceptionCheck()) {
                    env->ExceptionClear();
                } else if (values && env->GetArrayLength(values) == 3) {
                    env->GetFloatArrayRegion(values, 0, 3, gyroData);
                    found = true;
                }
                if (values) env->DeleteLocalRef(values);
                if (found) break;
            }
        }
        env->DeleteLocalRef(cls);
        env->DeleteLocalRef(activity);
        if (found) return true;
    }

    // Controller mode never silently substitutes the handheld's gyro.
    return false;
    }

    if (gyroSensor == nullptr) {
        for (int i = 0; i < SDL_NumSensors(); i++) {
            if (SDL_SensorGetDeviceType(i) == SDL_SENSOR_GYRO) {
                gyroSensor = SDL_SensorOpen(i);
                break;
            }
        }
    }

    if (gyroSensor == nullptr) {
        gyroData[0] = 0;
        gyroData[1] = 0;
        gyroData[2] = 0;
        return false;
    }

    SDL_SensorUpdate();
    if (SDL_SensorGetData(gyroSensor, gyroData, 3) != 0) return false;

    float gyroX = gyroData[0];
    float gyroY = gyroData[1];
    switch (SDL_GetDisplayOrientation(0)) {
        case SDL_ORIENTATION_PORTRAIT:
            break;
        case SDL_ORIENTATION_PORTRAIT_FLIPPED:
            gyroData[0] = -gyroX;
            gyroData[1] = -gyroY;
            break;
        case SDL_ORIENTATION_LANDSCAPE:
            gyroData[0] = -gyroY;
            gyroData[1] = gyroX;
            break;
        case SDL_ORIENTATION_LANDSCAPE_FLIPPED:
            gyroData[0] = gyroY;
            gyroData[1] = -gyroX;
            break;
        case SDL_ORIENTATION_UNKNOWN:
            break;
    }
    return true;
}
#endif

} // namespace Ship
