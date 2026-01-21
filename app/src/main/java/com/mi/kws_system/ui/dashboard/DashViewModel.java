package com.mi.kws_system.ui.dashboard;

import androidx.lifecycle.LiveData;
import androidx.lifecycle.MutableLiveData;
import androidx.lifecycle.ViewModel;

public class DashViewModel extends ViewModel {

    private final MutableLiveData<String> mText;

    public DashViewModel() {
        mText = new MutableLiveData<>();
        mText.setValue("结果都在我这哈～～");
    }

    public LiveData<String> getText() {
        return mText;
    }
}