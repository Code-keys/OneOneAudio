package com.mi.kws_system.ui.notifications;
import static com.mi.kws_system.Utils.safe_sleep;

import com.github.mikephil.charting.charts.ScatterChart;
import com.mi.kws_system.Utils;
import com.mi.kws_system.ui.dashboard.AudioRecorder;
import com.mi.kws_system.ui.home.AudioTracker;
import com.mi.kws_system.ui.Dim2View;


import android.os.Bundle;
import android.util.Log;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.CompoundButton;
import android.widget.Switch;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.fragment.app.Fragment;
import androidx.lifecycle.ViewModelProvider;

import com.mi.kws_system.databinding.FragmentNotificationsBinding;

public class NotificationsFragment extends Fragment
{
    private static String TAG = "Tunning: ";
    private FragmentNotificationsBinding binding;
    private Dim2View view1, view2;
    private ScatterChart signal;
    private Switch mic_l, mic_r, mic_b, spk;

    private AudioTracker mAudioTracker = null;
    private AudioThread mAudioRecorder = null;

    public View onCreateView(@NonNull LayoutInflater inflater,
                             ViewGroup container, Bundle savedInstanceState) {
        NotificationsViewModel notificationsViewModel = new ViewModelProvider(this).get(NotificationsViewModel.class);

        binding = FragmentNotificationsBinding.inflate(inflater, container, false);
        View root = binding.getRoot();

        final TextView textView = binding.textVip;
        notificationsViewModel.getText().observe(getViewLifecycleOwner(), textView::setText);

        view1 = binding.v1; view2 = binding.v2;

        mic_l = binding.micL; signal = binding.signal; mic_r = binding.micR; mic_b = binding.micBack;
        spk = binding.spk;

        mAudioRecorder = new AudioThread("TASK_TUNIING-MIC-1-with_fft");
        mAudioRecorder.start();

        mic_l.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){
                    mAudioRecorder._isleep = false;
                } else {
                    mAudioRecorder._isleep = true;

                    Log.d(TAG, "floatData: " + mAudioRecorder.floatData.length);
                    Utils.DrawPoints(signal, mAudioRecorder.floatData, mAudioRecorder.floatData.length);

                    Log.d(TAG, "SpecData stft: " + mAudioRecorder.hop + " * " + mAudioRecorder.n_fft + ", " +  mAudioRecorder.SpecData.length);
                    view2.hotFix2D( mAudioRecorder.SpecData, mAudioRecorder.n_fft, mAudioRecorder.hop);
                }
            }
        });
        mic_r.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                if (b){     };
            }
        });
        spk.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton compoundButton, boolean b) {
                boolean stop = false;
                if (b){
                    mAudioTracker = new AudioTracker("cai-qin-du-kou-30s.wav");
                    mAudioTracker.start();
                    new Thread(new Runnable() {
                        @Override
                        public void run() {
                            while (mAudioTracker.is_runing) mAudioTracker.write();
                        };
                    }).start();
                    Log.d(TAG, "mAudioTracker start+write !");
                }else{
                    mAudioTracker.release();
                    Log.d(TAG, "mAudioTracker releaseed !");
                }
            }
        });
        return root;
    }

    private class AudioThread extends Thread
    {
        private AudioRecorder recorder = null;
        private boolean _exit = false, _isleep = false;
        private float[] floatData = null;
        private float[] SpecData  = null;
        private int n_fft = 0, hop=256;

        AudioThread(String session){
            setName( session );
            AudioRecorder.context = getContext();
            recorder = new AudioRecorder(session + ".pcm");
            recorder.start();
            _exit = false;
            _isleep = true;
            floatData = new float[recorder.all_offset / recorder.getBitWtdth()];
            SpecData = new float[recorder.all_offset / recorder.getBitWtdth()];
        }

        @Override
        public void run()
        {
            if (recorder == null) return;
            while (!_exit && recorder != null)
            {
                if (_isleep)
                    safe_sleep(10);
                else {
                    recorder.read();
                    Utils.mfc(recorder.audioRecordData, floatData, recorder.all_offset, recorder.getBitWtdth());
                    n_fft = Utils.stft(floatData, floatData.length, SpecData, hop * 2, hop);
                }
            }
            super.run();
        }
    }

    @Override
    public void onDestroyView() {
        super.onDestroyView();
        binding = null;
    }
}