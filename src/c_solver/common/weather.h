#ifndef WEATHER_H
#define WEATHER_H

typedef enum {
    WEATHER_SUNNY = 0,
    WEATHER_HOT = 1,
    WEATHER_SANDSTORM = 2
} Weather;

typedef enum {
    WEATHER_MODE_UNIFORM = 0,
    WEATHER_MODE_STATISTIC = 1,
    WEATHER_MODE_ADVERSARIAL = 2,
    WEATHER_MODE_CONSTRAINED = 3
} WeatherMode;

void generate_weather(int *out, int days, WeatherMode mode, int max_sandstorm, int level);
const char *weather_name(Weather w);

#endif
