#include "calcw.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int calc_w(int target, int guess)
{
    int diff = abs(target - guess);
    if (diff > 51)
        if (target > guess)
            return 3;
        else
            return -3;
    else if (diff > 25) //*1.5
        if (target > guess)
            return 2;
        else
            return -2;
    else if (diff > 1)
        if (target > guess)
            return 1;
        else
            return -1;
    else
        return 0; // found
}