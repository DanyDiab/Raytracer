#pragma once

enum ProjectionType{
    ORTHOGRAPHIC,
    PERSPECTIVE
};

struct CamQuality{
    public:
        int SamplesPerPixel;
        int maxNumBounces;
};

struct CamProjection{
    public:
        ProjectionType projType;
        float fov;
};

struct CamInfo{
    public:
        CamQuality quality;
        CamProjection projection;
};
