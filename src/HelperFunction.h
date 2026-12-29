#ifndef HELPERFUNCTION_H
#define HELPERFUNCTION_H

struct DictItem
{
    const char *key;
    const uint8_t *value;
    uint8_t size;
};

static inline uint8_t modPositif(int value, int modulus)
{
    int remainder = value % modulus;
    if (remainder < 0)
    {
        remainder += modulus;
    }
    return static_cast<uint8_t>(remainder);
}

static inline uint8_t getNavPos_BasedOnEncoder(int encoderPos, int origin, int numOptions)
{
    if (numOptions <= 0)
    {
        return 0;
    }

    int relativePos = encoderPos - origin;
    return modPositif(relativePos, numOptions);
}

#endif