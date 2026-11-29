"""Daily imagery and civilian traffic density layers for Stark Orbit."""
import csv
import datetime as dt
import io
import json
import math
from collections import Counter
from urllib.parse import urlencode
from urllib.request import Request, urlopen

import numpy as np
from PIL import Image


def download(url, limit):
    req = Request(url, headers={"User-Agent": "StarkOrbit/1.0"})
    with urlopen(req, timeout=20) as stream:
        data = stream.read(limit + 1)
    if len(data) > limit:
        raise ValueError("Feed exceeds size limit")
    return data


def cell(x, y):
    x, y = float(x), float(y)
    if not (-180 <= x <= 180 and -90 <= y <= 90):
        raise ValueError("Invalid position")
    return min(177.5, math.floor(x / 5) * 5 + 2.5), min(87.5, math.floor(y / 5) * 5 + 2.5)


def load_layer(name, filename=None):
    if name == "Flights":
        data = json.loads(download("https://opensky-network.org/api/states/all", 12_000_000))
        bins = Counter(cell(s[5], s[6]) for s in data.get("states") or []
                       if s[5] is not None and s[6] is not None and not s[8])
        stamp = dt.datetime.fromtimestamp(data["time"], dt.timezone.utc)
        return bins, f"OpenSky • airborne reports • {stamp:%Y-%m-%d %H:%M UTC}"
    if name == "Ships":
        with open(filename, encoding="utf-8-sig", newline="") as stream:
            rows = csv.DictReader(stream)
            columns = {c.lower(): c for c in rows.fieldnames or []}
            if not {"lon", "lat"} <= columns.keys():
                raise ValueError("AIS CSV needs LON and LAT columns")
            bins = Counter()
            dates = []
            for i, row in enumerate(rows):
                if i >= 100000:
                    raise ValueError("Please use a CSV with at most 100,000 reports")
                try:
                    bins[cell(row[columns["lon"]], row[columns["lat"]])] += 1
                except (ValueError, TypeError):
                    continue
                if "basedatetime" in columns:
                    dates.append(row[columns["basedatetime"]][:10])
        if not bins:
            raise ValueError("No valid AIS positions")
        period = f"{min(dates)} – {max(dates)}" if dates else "observation date unknown"
        return bins, f"Imported AIS • report density • {period}"
    if name == "Quakes":
        data = json.loads(download("https://earthquake.usgs.gov/earthquakes/feed/v1.0/summary/all_day.geojson", 4_000_000))
        bins = Counter(cell(*f["geometry"]["coordinates"][:2]) for f in data["features"])
        stamp = dt.datetime.fromtimestamp(data["metadata"]["generated"]/1000, dt.timezone.utc)
        return bins, f"USGS • last 24 hours • {stamp:%Y-%m-%d %H:%M UTC}"
    day = dt.datetime.now(dt.timezone.utc).date() - dt.timedelta(days=2)
    query = urlencode(dict(SERVICE="WMS", VERSION="1.1.1", REQUEST="GetMap",
        LAYERS="MODIS_Terra_CorrectedReflectance_TrueColor", STYLES="", SRS="EPSG:4326",
        BBOX="-180,-90,180,90", WIDTH=720, HEIGHT=360, FORMAT="image/jpeg", TIME=str(day)))
    raw = download("https://gibs.earthdata.nasa.gov/wms/epsg4326/best/wms.cgi?" + query, 1_000_000)
    with Image.open(io.BytesIO(raw)) as image:
        if image.size != (720, 360):
            raise ValueError("Unexpected imagery dimensions")
        return np.array(image.convert("RGB")), f"NASA GIBS • Terra true colour • {day}"


def hemisphere(texture, lon, lat, diameter, resolution=320):
    # Render at bounded resolution before scaling for display.
    size = min(resolution, diameter)
    axis = (np.arange(size) + .5) * 2 / size - 1
    x, y = np.meshgrid(axis, -axis)
    depth = np.sqrt(np.maximum(0, 1 - x*x - y*y))
    tilt = math.radians(lat)
    phi = np.arcsin(np.clip(y*math.cos(tilt) + depth*math.sin(tilt), -1, 1))
    lam = math.radians(lon) + np.arctan2(x, depth*math.cos(tilt) - y*math.sin(tilt))
    h,w = texture.shape[:2]
    pixels = texture[np.clip(((.5-phi/math.pi)*h).astype(int),0,h-1),
                     ((.5+lam/(2*math.pi))*w).astype(int)%w].copy()
    pixels[x*x+y*y>1] = (5,10,14)
    return Image.fromarray(pixels).resize((diameter,diameter))
