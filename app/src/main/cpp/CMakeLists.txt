cmake_minimum_required(VERSION 3.22.1)

# For Debug
set(DEBUG "
/home/mi/Android/android-ndk-r26d/./toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-addr2line \
        -Cfie ./app/build/intermediates/cxx/Debug/4o1z4qlw/obj/arm64-v8a/libkws_system.so 0000000000048bdc
")
project("kws_system" C CXX ASM)

enable_language(ASM)

set(DSPLIBSRC
        dsp-filter/iir/Biquad.cpp
        dsp-filter/iir/Butterworth.cpp
        dsp-filter/iir/Cascade.cpp
        dsp-filter/iir/ChebyshevI.cpp
        dsp-filter/iir/ChebyshevII.cpp
        dsp-filter/iir/Custom.cpp
        dsp-filter/iir/PoleFilter.cpp
        dsp-filter/iir/RBJ.cpp

        dsp-filter/IIR.cpp
        dsp-filter/HRIR.cpp

        dsp-filter/MFC.c
        dsp-filter/DRC.c
        dsp-filter/DCR.c
        dsp-filter/BEAM.c
        dsp-filter/vFFT.c
        dsp-filter/fft_ifft.c
        dsp-filter/stft_istft.c
)

set(SHERPA_LIBSRC
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/speech_enhance-gtcrn.c
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/vprint-speaker_identification.c
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/asr_whisper.cpp
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/asr_wenet_ctc.cpp
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/asr_wenet_ctc.c
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/vad-ten.cpp
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/kws_system.cpp
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/kws_system.c
        sherpa-onnx-v1.12.14-linux-aarch64-jni/demos/kokoro-tts-zh-en.c
)

include_directories(
        RTOS/
        RTOS/include
        RTOS/MemMang

        RTOS/portable
        RTOS/portable/ARMv8M/non_secure
        RTOS/portable/ARMv8M/non_secure/portable/GCC/ARM_CM33_NTZ

)
set(RTOS_LIBSRC
        RTOS/MAIN..cpp

        RTOS/croutine.c
        RTOS/event_groups.c
        RTOS/list.c
        RTOS/queue.c
        RTOS/stream_buffer.c
        RTOS/tasks.c
        RTOS/timers.c
        RTOS/MemMang/heap_3.c

        RTOS/portable/ARMv8M/non_secure/port.c
        RTOS/portable/ARMv8M/non_secure/portable/GCC/ARM_CM33_NTZ/portasm.c

)

include_directories(
        ./
        ${CMAKE_CURRENT_SOURCE_DIR}/dsp-filter
        ${CMAKE_CURRENT_SOURCE_DIR}/sherpa-onnx-v1.12.14-linux-aarch64-jni/include
        ${CMAKE_CURRENT_SOURCE_DIR}/tflite/includes
)

add_library(kws_system SHARED
        sharpa_jni_sw.cpp sharpa_jni_hw.cpp

        utils.cpp

        tflite/demos/face-detect.c

        ${SHERPA_LIBSRC}

        ${DSPLIBSRC}

        ${RTOS_LIBSRC}
)

#add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/AIStack/SampleApp/src)

find_library( log-lib log )

target_link_libraries(kws_system
PRIVATE
        ${log-lib}
        ${CMAKE_CURRENT_SOURCE_DIR}/sherpa-onnx-v1.12.14-linux-aarch64-jni/lib/libsherpa-onnx-cxx-api.so
        ${CMAKE_CURRENT_SOURCE_DIR}/sherpa-onnx-v1.12.14-linux-aarch64-jni/lib/libsherpa-onnx-c-api.so
        ${CMAKE_CURRENT_SOURCE_DIR}/sherpa-onnx-v1.12.14-linux-aarch64-jni/lib/libonnxruntime.so

        ${CMAKE_CURRENT_SOURCE_DIR}/tflite/jnilibs/arm64-v8a/libtensorflowlite_jni.so

        ${CMAKE_CURRENT_SOURCE_DIR}/dsp-filter/libfftw3.a
)

# 00000000000266c4