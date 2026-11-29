"""On-demand globe instruments and bounded local observation archive."""
import asyncio
import datetime as dt
import io
import json
import math
import os
from pathlib import Path
import sqlite3
import time

import numpy as np
from PIL import Image, ImageDraw
from orbit_layers import download


def archive(feed=None, rows=None, stamp=None):
    folder=Path(os.environ.get("XDG_STATE_HOME") or Path.home()/".local/state")/"stark-orbit"
    folder.mkdir(parents=True,exist_ok=True,mode=0o700)
    with sqlite3.connect(folder/"observations.sqlite") as db:
        db.execute("CREATE TABLE IF NOT EXISTS observations(id INTEGER PRIMARY KEY,feed TEXT,stamp TEXT,payload TEXT)")
        if feed is not None:
            db.execute("INSERT INTO observations(feed,stamp,payload) VALUES (?,?,?)",
                       (feed,stamp.isoformat(),json.dumps(rows[:2000])))
            db.execute("DELETE FROM observations WHERE id NOT IN (SELECT id FROM observations ORDER BY id DESC LIMIT 64)")
            return
        return [(f,json.loads(s),dt.datetime.fromisoformat(t)) for f,t,s in db.execute(
            "SELECT feed,stamp,payload FROM observations ORDER BY id")]


async def ships(high):
    import websockets
    key=os.environ.get("AISSTREAM_API_KEY")
    if not key:raise ValueError("Set AISSTREAM_API_KEY before starting Stark Orbit")
    reports={}
    async with websockets.connect("wss://stream.aisstream.io/v0/stream",open_timeout=8,close_timeout=1) as ws:
        await ws.send(json.dumps({"APIKey":key,"BoundingBoxes":[[[-90,-180],[90,180]]],"FilterMessageTypes":["PositionReport"]}))
        end=time.monotonic()+10
        while len(reports)<(500 if high else 100) and time.monotonic()<end:
            try: msg=json.loads(await asyncio.wait_for(ws.recv(),max(.01,end-time.monotonic())))
            except asyncio.TimeoutError:break
            if "error" in msg:raise ValueError("AIS subscription rejected")
            meta=msg.get("MetaData",{})
            pos=msg.get("Message",{}).get("PositionReport",{})
            if not pos or not (-90<=pos.get("Latitude",91)<=90 and -180<=pos.get("Longitude",181)<=180):continue
            ident=pos.get("UserID")
            if ident:
                reports[ident]=(f'{meta.get("ShipName","").strip()} [{ident}]',pos["Longitude"],pos["Latitude"],meta.get("time_utc",""))
    return list(reports.values())


def terrain(lon,lat,high):
    z=11 if high else 9
    n=2**z
    x=int((lon+180)/360*n)%n
    y=int((1-math.asinh(math.tan(math.radians(max(-85,min(85,lat)))))/math.pi)/2*n)
    raw=download(f"https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{x}/{y}.png",600000)
    with Image.open(io.BytesIO(raw)) as tile:
        rgb=np.asarray(tile.convert("RGB"),dtype=float)
    height=rgb[:,:,0]*256+rgb[:,:,1]+rgb[:,:,2]/256-32768
    size=64 if high else 32
    heights=height[::256//size,::256//size]
    span=max(100,float(np.ptp(heights)))
    shade=(heights-heights.min())/span
    canvas=Image.new("RGB",(520,360),"#06141c")
    draw=ImageDraw.Draw(canvas)
    def project(i,j):
        return (260+(j-i)*220/size,80+(i+j)*110/size-shade[i,j]*60)
    for i in range(size-1):
        for j in range(size-1):
            v=shade[i,j]
            draw.polygon([project(i,j),project(i,j+1),project(i+1,j+1),project(i+1,j)],
                         fill=(int(24+93*v),int(80+113*v),int(90+90*v)),outline="#386879")
    draw.text((8,335),f"Elevation {height.min():.0f} to {height.max():.0f} m | Mapzen Terrain Tiles",fill="white")
    return canvas


def london():
    data=json.loads(download("https://api.tfl.gov.uk/Road/all/Disruption",4000000))
    return [(x.get("location") or x.get("category","London road"),None,None,
             (x.get("comments") or "")[:350]) for x in data]
