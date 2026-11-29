#ifndef PARAM_H
    #define PARAM_H
    #define COUNT_OF(x) ((sizeof(x)/sizeof(0[x])) / ((size_t)(!(sizeof(x) % sizeof(0[x])))))

    #define MPH_TO_FPS(MPH) 1.46666f * MPH
    #define KPH_TO_FPS(KPH) 0.91134f * KPH
    #define MPS_TO_FPS(MPS) 3.28084f * MPS
    #define M_TO_FT(M)      3.28084f * M
    #define TO_MICRON(DIAM) 0.000001 * DIAM

    // To be calculated from json config
    #define STOPPING_DIST   M_TO_FT((V0 * (TO_MICRON(DROPLET_DIAM)) * (TO_MICRON(DROPLET_DIAM)) * RHO_s) / (18 * RHO_a * VISC_a));
    #define TERM_VELOCITY   MPS_TO_FPS(6) // For 400 to 600 microns

    #define NUM_TRACKS      50
    #define DIST_BTW_TRACKS 50
    #define HALF_PI         1.57079
    #define MARGIN_OF_ERROR 0.05f
    #define SPRAY_THRESHOLD 167
    #define DROPLET_DIAM    400         
    // #define C               0.5f        // Drag coefficient of a sphere
    // #define RHO_a           1.24f       // Density of air in kg/m^3
    // #define RHO_s           997         // Density of spray in kg/m^3
    // #define RHO_d           1.0         // Density of droplet
    // #define V0              17          // This is an estimate (ranges between 15-25 m/s)
    // #define VISC_a          0.000015    // Kinematic viscosity of air
    // #define G               9.81        // Acceleration via gravity

    #define CONF_THRESH     0.4f
#endif