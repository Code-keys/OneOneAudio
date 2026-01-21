package com.mi.kws_system.algoes;

import android.util.Log;
import java.util.concurrent.BlockingDeque;
import java.util.concurrent.LinkedBlockingDeque;

public class denoise_system extends Thread{
    private final static String TAG = "XCX denoise_system ";
    public static boolean sd_inited = false;
    public denoise_system(){
        Log.d(TAG, "denoise_system thread start");
    }
    @Override
    public void run() {
        super.run();
    }
    public static native long sd_gtcrn_init(String model); // speech_d_enoise_gtcrn_init
    public static native int sd_gtcrn_infer(float[] data_in, int n, int sr, float[] data_out);
    public static native void sd_gtcrn_exit(long hdr);
}
