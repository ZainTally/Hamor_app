#pragma once
struct CameraHooks {
    void  (*key)(unsigned char);
    void  (*click)(int x, int y);
    bool  (*blocked)(float x, float z);
    float (*ground)(float x, float z);
    bool  (*ride)(float dt, float forward, float turn, float target[3]); // true = راكب
};
void initCamera(const CameraHooks& hooks);
void applyCamera();
void setCameraView(float x, float z, float yawDeg, float pitchDeg);
void getCameraPos(float& x, float& z);
