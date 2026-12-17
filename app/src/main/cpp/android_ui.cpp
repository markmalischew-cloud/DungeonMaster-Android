#include "ui.hpp"
#include <jni.h>
#include <string>
#include <vector>

namespace {
JavaVM* g_vm = nullptr;
jobject g_activity = nullptr;
jmethodID g_append = nullptr;
jmethodID g_readLine = nullptr;
jmethodID g_choose = nullptr;
jmethodID g_pause = nullptr;
jmethodID g_clear = nullptr;

JNIEnv* envForThread(bool& attached) {
    attached = false;
    JNIEnv* env = nullptr;
    if (g_vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        if (g_vm->AttachCurrentThread(reinterpret_cast<void**>(&env), nullptr) != JNI_OK) return nullptr;
        attached = true;
    }
    return env;
}
std::string fromJString(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    std::string result = chars ? chars : "";
    if (chars) env->ReleaseStringUTFChars(value, chars);
    return result;
}
void append(const std::string& value) {
    bool attached = false; JNIEnv* env = envForThread(attached); if (!env) return;
    jstring text = env->NewStringUTF(value.c_str());
    env->CallVoidMethod(g_activity, g_append, text);
    env->DeleteLocalRef(text);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) g_vm->DetachCurrentThread();
}
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
    g_vm = vm; return JNI_VERSION_1_6;
}

extern int DungeonMain(int argc, char** argv);
extern "C" JNIEXPORT void JNICALL
Java_com_example_dungeonmaster_GameActivity_nativeStart(JNIEnv* env, jclass, jobject activity) {
    g_activity = env->NewGlobalRef(activity);
    jclass cls = env->GetObjectClass(activity);
    g_append = env->GetMethodID(cls, "appendText", "(Ljava/lang/String;)V");
    g_readLine = env->GetMethodID(cls, "readLine", "(Ljava/lang/String;)Ljava/lang/String;");
    g_choose = env->GetMethodID(cls, "choose", "(Ljava/lang/String;[Ljava/lang/String;[Ljava/lang/String;[Z)Ljava/lang/String;");
    g_pause = env->GetMethodID(cls, "pauseGame", "()V");
    g_clear = env->GetMethodID(cls, "clearText", "()V");
    if (!g_append || !g_readLine || !g_choose || !g_pause || !g_clear) return;
    char arg0[] = "DungeonMaster"; char arg1[] = "--fast";
    char* args[] = { arg0, arg1 };
    DungeonMain(2, args);
    env->DeleteGlobalRef(g_activity); g_activity = nullptr;
}

namespace game { namespace ui {
void Init() { slow = false; }
void Say(const std::string& text, const char*) { if (!quiet) append(text + "\n"); }
void Story(const std::string& text, const char* color) { Say(text, color); }
void Title(const std::string& text, const char* color) { Say("\n◆ " + text + " ◆", color); }
void Clear() {
    bool attached=false; JNIEnv* env=envForThread(attached); if (!env) return;
    env->CallVoidMethod(g_activity,g_clear); if(env->ExceptionCheck()) env->ExceptionClear();
    if(attached) g_vm->DetachCurrentThread();
}
std::string ReadLine() {
    bool attached=false; JNIEnv* env=envForThread(attached); if(!env) return {};
    jstring prompt=env->NewStringUTF("Как вас зовут, герой?");
    auto result=static_cast<jstring>(env->CallObjectMethod(g_activity,g_readLine,prompt));
    std::string value=fromJString(env,result);
    env->DeleteLocalRef(prompt); if(result) env->DeleteLocalRef(result);
    if(env->ExceptionCheck()) env->ExceptionClear(); if(attached) g_vm->DetachCurrentThread();
    return value;
}
void Pause() {
    bool attached=false; JNIEnv* env=envForThread(attached); if(!env) return;
    env->CallVoidMethod(g_activity,g_pause); if(env->ExceptionCheck()) env->ExceptionClear();
    if(attached) g_vm->DetachCurrentThread();
}
std::string Bar(int value,int max,const char*,int width) {
    int filled=max>0 ? (value*width+max-1)/max : 0;
    std::string result;
    for(int i=0;i<width;++i) result += i<filled ? "▰" : "▱";
    return result+" "+std::to_string(value)+"/"+std::to_string(max);
}
} // namespace ui

std::string ConsoleController::Choose(const Menu& menu) {
    bool attached=false; JNIEnv* env=envForThread(attached); if(!env) return {};
    jclass stringClass=env->FindClass("java/lang/String");
    const jsize n=static_cast<jsize>(menu.options.size());
    jobjectArray labels=env->NewObjectArray(n,stringClass,nullptr);
    jobjectArray tags=env->NewObjectArray(n,stringClass,nullptr);
    jbooleanArray enabled=env->NewBooleanArray(n);
    std::vector<jboolean> flags; flags.reserve(menu.options.size());
    for(jsize i=0;i<n;++i){
        jstring label=env->NewStringUTF(menu.options[static_cast<std::size_t>(i)].label.c_str());
        jstring tag=env->NewStringUTF(menu.options[static_cast<std::size_t>(i)].tag.c_str());
        env->SetObjectArrayElement(labels,i,label); env->SetObjectArrayElement(tags,i,tag);
        env->DeleteLocalRef(label); env->DeleteLocalRef(tag);
        flags.push_back(menu.options[static_cast<std::size_t>(i)].enabled ? JNI_TRUE : JNI_FALSE);
    }
    env->SetBooleanArrayRegion(enabled,0,n,flags.data());
    jstring kind=env->NewStringUTF(menu.kind.c_str());
    auto chosen=static_cast<jstring>(env->CallObjectMethod(g_activity,g_choose,kind,labels,tags,enabled));
    std::string result=fromJString(env,chosen);
    env->DeleteLocalRef(kind); env->DeleteLocalRef(labels); env->DeleteLocalRef(tags); env->DeleteLocalRef(enabled);
    if(chosen) env->DeleteLocalRef(chosen); if(env->ExceptionCheck()) env->ExceptionClear();
    if(attached) g_vm->DetachCurrentThread(); return result;
}
} // namespace game
