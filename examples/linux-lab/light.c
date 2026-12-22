#include "light.h"

int light_is_on(int value, int threshold)
{
    return value < threshold;
}
