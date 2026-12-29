#include "timeframe.h"

// =======================================================================================
// =============================== PRESET =================================================
// =======================================================================================

int64_t timeframe_to_ms(Timeframe tf)
{
    return static_cast<int64_t>(tf);
}

// =======================================================================================
// =============================== CUSTOM =================================================
// =======================================================================================

int64_t custom_tf_to_ms(const CustomTimeframe& tf)
{
    int64_t v = tf.value;

    switch (tf.unit)
    {
    case TFUnit::Seconds: return v * 1000LL;
    case TFUnit::Minutes: return v * 60000LL;
    case TFUnit::Hours:   return v * 3600000LL;
    case TFUnit::Days:    return v * 86400000LL;
    case TFUnit::Weeks:   return v * 604800000LL;
    case TFUnit::Months:  return v * 2592000000LL;   // 30 days
    case TFUnit::Years:   return v * 31536000000LL;
    }

    // fallback
    return 60000;
}

// =======================================================================================
// =============================== NORMALIZATION ==========================================
// =======================================================================================
//
// Matches TradingView behavior:
// - invalid values are NOT rejected
// - converted to valid higher units when possible
//

CustomTimeframe normalize_tf(CustomTimeframe tf)
{
    if (tf.value <= 0)
        tf.value = 1;

    if (tf.unit == TFUnit::Minutes && tf.value >= 60)
    {
        int hours = tf.value / 60;
        int mins = tf.value % 60;

        if (mins == 0)
            return { hours, TFUnit::Hours };

        return tf;
    }

    if (tf.unit == TFUnit::Seconds && tf.value >= 60)
    {
        int mins = tf.value / 60;
        return { mins, TFUnit::Minutes };
    }

    if (tf.unit == TFUnit::Hours && tf.value >= 24)
    {
        int days = tf.value / 24;
        return { days, TFUnit::Days };
    }

    return tf;
}
