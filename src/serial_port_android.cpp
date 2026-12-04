#include "serial_port.hpp"
#include <SDL.h>
#include <jni.h>

static jclass getBridgeClass(JNIEnv* env) {
    jobject activity = static_cast<jobject>(SDL_AndroidGetActivity());
    if (!activity) return nullptr;
    jclass actCls = env->GetObjectClass(activity);
    jmethodID getCL = env->GetMethodID(actCls, "getClassLoader", "()Ljava/lang/ClassLoader;");
    jobject cl = env->CallObjectMethod(activity, getCL);
    jclass clCls = env->FindClass("java/lang/ClassLoader");
    jmethodID loadClass = env->GetMethodID(clCls, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;");
    jstring name = env->NewStringUTF("org.libsdl.app.BluetoothBridge");
    jclass bridgeCls = static_cast<jclass>(env->CallObjectMethod(cl, loadClass, name));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        bridgeCls = nullptr;
    }
    env->DeleteLocalRef(name);
    env->DeleteLocalRef(clCls);
    env->DeleteLocalRef(cl);
    env->DeleteLocalRef(actCls);
    env->DeleteLocalRef(activity);
    return bridgeCls;
}

SerialPort::~SerialPort() {
    closePort();
}

bool SerialPort::openPort(const std::string& device, int) {
    closePort();
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jclass cls = getBridgeClass(env);
    if (!cls) return false;

    jmethodID mid = env->GetStaticMethodID(cls, "connect", "(Ljava/lang/String;)Z");
    jstring jdev = env->NewStringUTF(device.c_str());
    jboolean ok = env->CallStaticBooleanMethod(cls, mid, jdev);
    if (env->ExceptionCheck()) { env->ExceptionClear(); ok = JNI_FALSE; }

    env->DeleteLocalRef(jdev);
    env->DeleteLocalRef(cls);
    fd_ = ok ? 1 : -1;
    return ok == JNI_TRUE;
}

void SerialPort::closePort() {
    if (fd_ < 0) return;
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jclass cls = getBridgeClass(env);
    if (cls) {
        jmethodID mid = env->GetStaticMethodID(cls, "disconnect", "()V");
        env->CallStaticVoidMethod(cls, mid);
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(cls);
    }
    fd_ = -1;
}

bool SerialPort::writeData(const std::string& data) {
    if (fd_ < 0) return false;
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jclass cls = getBridgeClass(env);
    if (!cls) return false;

    jmethodID mid = env->GetStaticMethodID(cls, "writeData", "(Ljava/lang/String;)Z");
    jstring jdata = env->NewStringUTF(data.c_str());
    jboolean ok = env->CallStaticBooleanMethod(cls, mid, jdata);
    if (env->ExceptionCheck()) { env->ExceptionClear(); ok = JNI_FALSE; }

    env->DeleteLocalRef(jdata);
    env->DeleteLocalRef(cls);
    return ok == JNI_TRUE;
}

std::string SerialPort::readUntilPrompt(char prompt, int timeout_ms) {
    if (fd_ < 0) return "";
    JNIEnv* env = static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    jclass cls = getBridgeClass(env);
    if (!cls) return "";

    jmethodID mid = env->GetStaticMethodID(cls, "readUntilPrompt", "(II)Ljava/lang/String;");
    jstring jres = static_cast<jstring>(env->CallStaticObjectMethod(cls, mid, static_cast<jint>(prompt), static_cast<jint>(timeout_ms)));
    if (env->ExceptionCheck()) { env->ExceptionClear(); jres = nullptr; }

    std::string out;
    if (jres) {
        const char* chars = env->GetStringUTFChars(jres, nullptr);
        if (chars) {
            out = chars;
            env->ReleaseStringUTFChars(jres, chars);
        }
        env->DeleteLocalRef(jres);
    }
    env->DeleteLocalRef(cls);
    return out;
}