#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/live
base='latitude=34.8000&longitude=113.6700&timezone=Asia%2FShanghai&timeformat=unixtime'
curl -fsS --max-time 18 "https://api.open-meteo.com/v1/forecast?$base&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m,surface_pressure,visibility,uv_index&daily=temperature_2m_min,temperature_2m_max,precipitation_probability_max,weather_code,sunrise,sunset&forecast_days=7" > build/live/current.json
curl -fsS --max-time 18 "https://api.open-meteo.com/v1/forecast?$base&hourly=temperature_2m,weather_code,precipitation_probability,precipitation&forecast_hours=24" > build/live/hours.json
curl -fsS --max-time 18 "https://air-quality-api.open-meteo.com/v1/air-quality?$base&current=pm2_5,pm10,ozone,nitrogen_dioxide,sulphur_dioxide,carbon_monoxide" > build/live/air.json
wc -c build/live/*.json
