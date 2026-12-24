#include "Images.h"

namespace Images {

    const uint8_t * const Cab[2] = { Cab_Right, Cab_Left };
    const uint8_t * const Cab_Gear[2] = { Cab_Gear_Right, Cab_Gear_Left };

    const uint8_t * const Thruster[2][2] = {
        { Thruster_Right_0, Thruster_Right_1 },
        { Thruster_Left_0, Thruster_Left_1 },
    };

    const uint8_t * const Explode[4][2] = {
        { Explode_1_Right, Explode_1_Left },
        { Explode_2_Right, Explode_2_Left },
        { Explode_3_Right, Explode_3_Left },
        { Explode_4_Right, Explode_4_Left },
    };

    const uint8_t * const Customer_Wave[2] = { Customer_Wave_0, Customer_Wave_1 };
    const uint8_t * const Customer_Left[2] = { Customer_Left_0, Customer_Left_1 };
    const uint8_t * const Customer_Right[2] = { Customer_Right_0, Customer_Right_1 };

    const uint8_t * const Hail_Numbers[9] = {
        Hail_Number_1, Hail_Number_2, Hail_Number_3, Hail_Number_4, Hail_Number_5,
        Hail_Number_6, Hail_Number_7, Hail_Number_8, Hail_Number_9,
    };

    const uint8_t * const Dollars[5] = { Dollars_1, Dollars_2, Dollars_3, Dollars_4, Dollars_5 };

    const uint8_t * const Arrows[8] = { Arrow_U, Arrow_UR, Arrow_R, Arrow_DR, Arrow_D, Arrow_DL, Arrow_L, Arrow_UL };

    const uint8_t * const Sounds[4] = { Sound_Both, Sound_Music, Sound_SFX, Sound_None };

}
