"""Public transport and science feeds, loaded only when requested."""
import datetime as dt
import io
import json
import math
import subprocess
import tempfile
import xml.etree.ElementTree as ET

from PIL import Image
from orbit_layers import download


def catalogue(group='weather'):
    # Weather spacecraft only. Use published orbital elements and SGP4.
    from sgp4.api import Satrec
    raw = download(f"https://celestrak.org/NORAD/elements/gp.php?GROUP={group}&FORMAT=tle", 2000000)
    lines = raw.decode().strip().splitlines()
    entries = {}
    for name, first, second in zip(lines[::3], lines[1::3], lines[2::3]):
        if first.startswith("1 ") and second.startswith("2 "):
            entries[name.strip()] = Satrec.twoline2rv(first, second)
    if not entries:
        raise ValueError("No orbital elements available")
    return entries


def ground_track(satellite, start, samples):
    from sgp4.api import jday
    path = []
    for step in range(samples):
        t = start + dt.timedelta(minutes=110*step/(samples-1))
        jd, frac = jday(t.year,t.month,t.day,t.hour,t.minute,t.second+t.microsecond/1e6)
        err, (x,y,z), _ = satellite.sgp4(jd,frac)
        if err:
            raise ValueError("Orbital elements unavailable for this time")
        days = jd - 2451545 + frac
        gmst = 280.46061837 + 360.98564736629*days
        longitude = (math.degrees(math.atan2(y,x))-gmst+180)%360-180
        path.append((longitude,math.degrees(math.atan2(z,math.hypot(x,y)))))
    return path


def records(feed):
    if feed in ("Transit", "Ferries"):
        kind = "4" if feed=="Ferries" else "0,1,2,3"
        data=json.loads(download("https://api-v3.mbta.com/vehicles?include=route",5_000_000))
        routes={r["id"]:r["attributes"] for r in data.get("included",[])}
        rows=[]
        for v in data["data"]:
            a=v["attributes"]
            route=v["relationships"]["route"]["data"]["id"]
            if str(routes.get(route,{}).get("type")) not in kind.split(","): continue
            if a.get("longitude") is None or a.get("latitude") is None:continue
            rows.append((f'{route} • {a.get("label") or v["id"]}',a["longitude"],a["latitude"],a["updated_at"]))
        return rows
    if feed=="Airliners":
        data=json.loads(download("https://opensky-network.org/api/states/all",12_000_000))
        rows=[]
        for s in data.get("states") or []:
            call=(s[1] or "").strip()
            if call[:3] in {"AIC","IGO","BAW","DLH","AFR","UAL","DAL","AAL","SIA","QFA","UAE"} and call[3:].isdigit() and s[4] and s[5] is not None and s[6] is not None:
                rows.append((call,s[5],s[6],dt.datetime.fromtimestamp(s[4],dt.timezone.utc).isoformat()))
        return rows
    if feed=="Traffic":
        data=json.loads(download("https://data.cityofnewyork.us/resource/i4gi-tjb9.json?$limit=100&$order=data_as_of%20DESC",1_000_000))
        return [(f'{x.get("link_name","Road")} • {x.get("speed","?")} mph',None,None,x.get("data_as_of","")) for x in data]
    if feed=="News":
        rss=ET.fromstring(download("https://feeds.bbci.co.uk/news/world/rss.xml",1_000_000))
        return [(n.findtext("title"),None,None,n.findtext("pubDate","")) for n in rss.findall(".//item")]
    raise ValueError("Unknown feed")


def frames(feed, high):
    url=("https://radar.weather.gov/ridge/standard/CONUS_loop.gif" if feed=="Radar" else
         "https://pixelcaster.com/yosemite/webcams/sentinel.jpg")
    if feed=="Hawaii sky cam":url="https://www.cfht.hawaii.edu/cloudcam2/cloudcam1/cloudcam1.jpg"
    with Image.open(io.BytesIO(download(url,20_000_000))) as image:
        images=[]
        for i in range(min(getattr(image,"n_frames",1),12 if high else 4)):
            image.seek(i)
            frame=image.convert("RGB")
            frame.thumbnail((720,540) if high else (360,270))
            images.append(frame.copy())
    return images


def voice():
    with tempfile.TemporaryDirectory() as directory:
        recording = directory + "/speech.wav"
        subprocess.run(["arecord", "-q", "-d", "3", "-f", "S16_LE", "-r",
                        "16000", "-c", "1", "-t", "wav", recording],
                       timeout=8, check=True)
        result = subprocess.run(["pocketsphinx_continuous", "-infile", recording,
                                 "-logfn", "/dev/null"], capture_output=True,
                                text=True, timeout=15, check=True)
    return result.stdout.strip().lower()



def street_map(lon,lat,high):
    from PIL import ImageDraw
    from urllib.request import Request,urlopen
    z=12 if high else 9
    n=2**z
    x=int((lon+180)/360*n)%n
    lat=max(-85,min(85,lat))
    y=int((1-math.asinh(math.tan(math.radians(lat)))/math.pi)/2*n)
    url=f"https://tile.openstreetmap.org/{z}/{x}/{y}.png"
    req=Request(url,headers={"User-Agent":"StarkOrbit/1.1 (+https://github.com/diwakarsingh07/linux-stark)"})
    with urlopen(req,timeout=12) as response:
        image=Image.open(io.BytesIO(response.read(512000))).convert("RGB")
    pen=ImageDraw.Draw(image)
    pen.rectangle((0,236,256,256),fill="#051018")
    pen.text((4,239),"© OpenStreetMap contributors",fill="white")
    return image
