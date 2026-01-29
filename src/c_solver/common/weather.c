#include <stdlib.h>
#include "weather.h"

static Weather pick_weather_statistic_level4(double r)
{
    if (r < 0.40)
        return WEATHER_SUNNY;
    if (r < 0.75)
        return WEATHER_HOT;
    return WEATHER_SANDSTORM;
}

static Weather pick_weather_statistic_level3(double r)
{
    return (r < 0.50) ? WEATHER_SUNNY : WEATHER_HOT;
}

void generate_weather(int *out, int days, WeatherMode mode, int max_sandstorm, int level)
{
    if (level == 3)
    {
        for (int i = 0; i < days; i++)
        {
            double r = (double)rand() / RAND_MAX;
            if (mode == WEATHER_MODE_ADVERSARIAL)
                out[i] = WEATHER_HOT;
            else if (mode == WEATHER_MODE_STATISTIC)
                out[i] = pick_weather_statistic_level3(r);
            else
                out[i] = (r < 0.50) ? WEATHER_SUNNY : WEATHER_HOT;
        }
        return;
    }

    if (mode == WEATHER_MODE_ADVERSARIAL)
    {
        int sand_left = (max_sandstorm > 0) ? max_sandstorm : days;
        for (int i = 0; i < days; i++)
        {
            if (sand_left > 0)
            {
                out[i] = WEATHER_SANDSTORM;
                sand_left--;
            }
            else
            {
                out[i] = WEATHER_HOT;
            }
        }
        return;
    }

    if (mode == WEATHER_MODE_CONSTRAINED)
    {
        int sand_used = 0;
        for (int i = 0; i < days; i++)
        {
            int draw = rand() % 3;
            if (draw == WEATHER_SANDSTORM && sand_used < max_sandstorm)
            {
                out[i] = WEATHER_SANDSTORM;
                sand_used++;
            }
            else
            {
                out[i] = (rand() % 2 == 0) ? WEATHER_SUNNY : WEATHER_HOT;
            }
        }
        return;
    }

    for (int i = 0; i < days; i++)
    {
        double r = (double)rand() / RAND_MAX;
        if (mode == WEATHER_MODE_STATISTIC)
            out[i] = pick_weather_statistic_level4(r);
        else
            out[i] = (Weather)(rand() % 3);
    }
}

const char *weather_name(Weather w)
{
    switch (w)
    {
    case WEATHER_SUNNY:
        return "SUNNY";
    case WEATHER_HOT:
        return "HOT";
    case WEATHER_SANDSTORM:
        return "SANDSTORM";
    default:
        return "UNKNOWN";
    }
}
