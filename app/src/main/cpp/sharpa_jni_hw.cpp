#define TAG "XCX JNI-HW: "
#include "utils.h"

#include <jni.h>
#include <chrono>
#include <stdlib.h>
#include <string.h>

extern "C"
{
    int*  audioread_wav(const char *file_path, char* data);
}

extern "C"
JNIEXPORT jbyteArray JNICALL
Java_com_mi_kws_1system_Utils_getAudioWaveHdr(JNIEnv *env, jclass clazz, jstring s, jintArray jfm)
{
    const char* wav = env->GetStringUTFChars(s, nullptr);
    jint*   fm = env->GetIntArrayElements(jfm, 0);

    int* fmt = audioread_wav(wav, nullptr);

    fm[0] = fmt[0];fm[1] = fmt[1];fm[2] = fmt[2]; fm[3] = fmt[3];

    jbyteArray jbArray = env->NewByteArray(fmt[3]);
    jbyte *   buff = env->GetByteArrayElements(jbArray, 0);

    audioread_wav(wav, (char*) buff);

    env->ReleaseByteArrayElements(jbArray, buff, 0);

    env->ReleaseStringUTFChars(s, wav);
    env->ReleaseIntArrayElements(jfm, fm, 0);

    return jbArray;
}

extern "C"
{
    enum {
        LOW_PASS = 0,
        HIGH_PASS,
        BANK_PASS,
        ALL_PASS_0_5,
        ALL_PASS_1,
        ALL_PASS_2,
        ALL_PASS_3,
        POINT_ALLPASS,
        LR_ALLPASS
    };
    void* iir_init(int, int, double, double, double);
    int   iir_infer(int tpe, float*, int sz);
    void  iir_reset();

    int main_blink( void );
};

extern "C"
JNIEXPORT void JNICALL
Java_com_mi_kws_1system_Utils_globalInit(JNIEnv *env, jclass clazz) {
    TIME_EVAL_START
    __android_log_print(ANDROID_LOG_DEBUG, TAG, "CX2CN %d", 0);
    TIME_EVAL_END("Java_com_mi_kws1_system_AlgoJNI_globalInit")

//    ALOGD("globalInit: LOW  %p ", iir_init(4, 48000, 200, 0));
//    ALOGD("globalInit: HIGH %p ", iir_init(4, 48000, 0, 900));
//    ALOGD("globalInit: BANK %p ", iir_init(4, 48000, 20, 20000));
//    ALOGD("globalInit: BANK %p ", iir_init(4, 48000, 0, 0));

    //IIR 全通滤波器： 实现左右方位感，人的最大 ITD 约为 0.6ms（600μs）。为了产生明显的定位效果，0.2ms + 48KHz。d ≈ tan(2 * π * τ * Fs) ≈ tan(2 * π * 0.0002 * 48000) ≈ tan(6.03) ≈ -0.291

    //IIR 低通滤波器：实现距离感
    //  近距离（如 1 米）：几乎不需要滤波，或使用一个非常高的截止频率（如 15kHz）。
    //  中距离（如 10 米）：需要适度的高频衰减，设置一个中等的截止频率，例如 8kHz。
    //  远距离（如 50 米）：需要大量的高频衰减，设置一个较低的截止频率，例如 3kHz。

}

extern "C"
JNIEXPORT jboolean JNICALL
Java_com_mi_kws_1system_Utils_mfc(JNIEnv *env, jclass thiz, jbyteArray source, jfloatArray dest,
                                  jint sz_in, jint bw) {
    jbyte  * src = env->GetByteArrayElements(source, nullptr);
    jfloat * dst = env->GetFloatArrayElements(dest, nullptr);
    memset(dst, 0, sz_in);
    switch (bw) {
        case 2:{
            int16_t * srcc = (int16_t*) src;
            for(int i=0; i < sz_in/bw ;i++) {
                dst[i] = 100 * srcc[i] / 32768.0;
            }
        }; break;
        case 4:{
            int32_t * srcc = (int32_t*) src;
            for(int i=0; i < sz_in/bw; i++) {
                dst[i] = srcc[i] / 2147483647.0;
            }
        }; break;
        default: break;
    }

    env->ReleaseByteArrayElements(source, src, 0);
    env->ReleaseFloatArrayElements(dest,  dst, 0);
    return true;
}


extern "C" int stft(float *signal, float *stft, int sz, int fft_len, int hop_len);

extern "C"
JNIEXPORT jint JNICALL
Java_com_mi_kws_1system_Utils_stft(JNIEnv *env, jclass clazz, jfloatArray source,
                                   jint sz, jfloatArray ffts, jint win, jint hop){
    jfloat * src = env->GetFloatArrayElements(source, nullptr);
    jfloat * dst = env->GetFloatArrayElements(ffts, nullptr);

    iir_infer(BANK_PASS, src, sz);

    memset(dst, 0, sz * 4);
    int ret = stft(src, dst, sz, win, hop);

    env->ReleaseFloatArrayElements(source, src, 0);
    env->ReleaseFloatArrayElements(ffts,  dst, 0);

    return ret;
}

extern "C"
{
    static void* global_hdr[ 80 ];            // 空间音频的HRIR 滤波器组
    static int location = 10;                // 空间音频的方位
    void* binauralizer_create(const char *hrir_calib_path, int block);
    void binauralizer_process_conv1d(void *hdr, const float *in_block, float *out_block, int frames); // #ifdef USING_CONV1D
    void binauralizer_process_stftistft(void *hdr, const float *in_block, float *out_block, int frames);
    void binauralizer_process_fftifft(void *hdr, const float *in_block, float *out_block, int frames);

    // 采用 M/S 编码算法来实现 “沉浸声” 效果。这是目前最可靠、效果最好的方法。
    static float deep_degree = 0.0;         // 沉浸声的参数
    void mid_side_coding(float* samples, int sz, float degree)
    {
        for (int i = 0; i < sz; i+=2)
        {
            float L = samples[ i ], R = samples[i+1];
            double Mid = (L+R)/2.0, Side = (L-R) / 2.0;
            double nSide = degree * Side;
            samples[ i ] = Mid + nSide;
            samples[i+1] = Mid - nSide;
        }
    };
}

extern "C"
JNIEXPORT long JNICALL
Java_com_mi_kws_1system_algoes_audio_1effects_initHrirCalibs(JNIEnv *env, jclass clazz, jstring path, int locIdx, int block_sz)
{
    const char* name = env->GetStringUTFChars(path, 0);
    if ( locIdx <= 70 and locIdx >= 0 )
        global_hdr[ locIdx ] = global_hdr[ 70 - locIdx ] = binauralizer_create(name, block_sz);

    ALOGD("initHrirCalibs: %p,          using %s,  location is (%d)", global_hdr[ locIdx ], name, locIdx);
    env->ReleaseStringUTFChars(path, name);
    return (long) global_hdr;
}

extern "C"
JNIEXPORT void JNICALL
Java_com_mi_kws_1system_algoes_audio_1effects_initEffectByUUID(JNIEnv *env, jclass clazz, jstring effect_uuid)
{
    const char* name = env->GetStringUTFChars(effect_uuid, 0);

    ALOGD("initEffectByUUID: '%s' enter", name);

    if (!strcmp(name, "空间音频"))
    {
        ALOGD("initEffectByUUID: 空间音频 at other ways", "");
    }
    if (!strcmp(name, "低音点增强"))
    {
        ALOGD("initEffectByUUID: 低音点增强 POINT_ALLPASS %p ", iir_init(POINT_ALLPASS, 4, 48000, 150, 9.0));
    }
    if (!strcmp(name, "沉浸声"))
    {
        deep_degree = 7.0;
        ALOGD("initEffectByUUID: 沉浸声 deep_degree  %f ", deep_degree);
    }
    env->ReleaseStringUTFChars(effect_uuid, name);
}

extern "C"
JNIEXPORT void JNICALL
Java_com_mi_kws_1system_algoes_audio_1effects_applyEffectByUUID(JNIEnv *env, jclass clazz, jstring effect_uuid,
                                                jbyteArray jsink_buffer, jint diff, jintArray fmts1,
                                                jbyteArray jeffect_buffer, jint sz, jintArray fmts2)
{
    TIME_EVAL_START

    const char* name = env->GetStringUTFChars(effect_uuid, 0);
    jint * fmt1 = env->GetIntArrayElements(fmts1, 0);
    jbyte * sink_buf = env->GetByteArrayElements(jsink_buffer, 0);
    jbyte * effect_buf = env->GetByteArrayElements(jeffect_buffer, 0);
//    jint * fmt2 = env->GetIntArrayElements(fmts2, 0);

    int sr = fmt1[0], chs = fmt1[1], bw = fmt1[2], N = sz / fmt1[2];
    ALOGD("applyEffectByUUID Enter:  %d %d %d %d", sr, bw, chs, N);

    float temp_buffer[ N ];

    switch ( bw ) {
        case 2:{
            auto * srcc = (int16_t*) (sink_buf + diff);
            for(int ch=0; ch < chs; ch++)
                for(int i=0; i < N / chs; i++)
                {
                    temp_buffer[chs * i + ch] = srcc[ chs * i + ch ] / 32768.0;
                }
        }; break;
        case 4:{
            auto * srcc = (int32_t*) (sink_buf + diff);
            for(int ch=0; ch < chs; ch++)
                for(int i=0; i < N / chs; i++)
                {
                    temp_buffer[chs * i + ch] = srcc[ chs * i + ch ] / 2147483647.0;
                }
        }; break;
        default:
            break;
    }

    if (!strcmp(name, "沉浸声"))
    {
        // // 采用 M/S 编码算法来实现 “沉浸声” 效果。这是目前最可靠、效果最好的方法。
//        static uint8_t rond = 0; rond++;
//        float degree = 1.0f + (rond % 48) / 8.0f;
//        ALOGD("changeEffectPercent: 沉浸声 to %d      %f", rond, degree);
        mid_side_coding(temp_buffer, N, deep_degree);
    }
    else if (!strcmp(name, "空间音频"))
    {   // 进阶 3D 空间音频（基于 HRTF，真实方位感）// HRIR数据集《多系列滤波器》
        static float* pre_cache = new float[2 * N];
        memcpy(pre_cache, pre_cache + N, N * 4 );
        memcpy(pre_cache + N, temp_buffer, N * 4 );

        ALOGD("binauralizer_process: 空间音频  %d, %p -> %d",N,  global_hdr[location % 36], 5  *  location);

        binauralizer_process_fftifft(global_hdr[location % 36], pre_cache+N, temp_buffer, N / 2);
    }
    else if (!strcmp(name, "低音点增强"))
    {
        iir_infer(POINT_ALLPASS, temp_buffer, N);
    }

    switch ( bw ) {
        case 2:{
            auto * dst_buf = (int16_t*) effect_buf;
            for(int i=0; i < N ;i++) {
                dst_buf[i] = temp_buffer[i] * 32768.0;
            }
        }; break;
        case 4:{
            auto * dst_buf = (int32_t*) effect_buf;
            for(int i=0; i < N; i++) {
                dst_buf[i] = temp_buffer[i] * 2147483647.0;
            }
        }; break;
        default:
            memcpy( effect_buf, sink_buf, sz);
            break;
    }

    env->ReleaseByteArrayElements(jsink_buffer, const_cast<jbyte *>(sink_buf), 0);
    env->ReleaseByteArrayElements(jeffect_buffer, effect_buf, 0);
    env->ReleaseIntArrayElements( fmts1, fmt1, 0);
//    env->ReleaseIntArrayElements(fmts2, fmt2, 0);

    TIME_EVAL_END("Java_com_mi_kws_1system_algoes_audio_1effects_applyEffectByUUID")
}

extern "C"
JNIEXPORT void JNICALL
Java_com_mi_kws_1system_algoes_audio_1effects_changeEffectPercent(JNIEnv *env, jclass clazz, jstring uuid, jfloat v)
{
    const char* name = env->GetStringUTFChars(uuid, 0);

    if (!strcmp(name, "低音点增强"))
    {
        ALOGD("changeEffectPercent: 低音增强 to x=%d    %p", int(v * 48000 / 2), iir_init(POINT_ALLPASS, 4, 48000, int(v * 48000 / 2), 12.0));
    }
    if (!strcmp(name, "沉浸声"))
    {
        deep_degree = 7.0f * v;
        ALOGD("changeEffectPercent: 沉浸声 to %f", deep_degree);
    }
    if(!strcmp(name, "空间音频")){
        location = int(72 * v);
        ALOGD("changeEffectPercent: 空间音频 to %d", location);
    }
    env->ReleaseStringUTFChars(uuid, name);
}