import datetime as dt
import asyncio
import sqlite3
from orbit_extra import archive, ships, terrain, london
import queue
import subprocess
import threading
import tkinter as tk
from tkinter import ttk
from PIL import ImageTk
from instruments import street_map, catalogue, frames, ground_track, records, voice


def console(root, high, focus, zoom, center):
    win=tk.Toplevel(root)
    win.title("Orbit • Instruments")
    feeds=("Street map","Terrain","Satellites","Science satellites","Amateur satellites","World AIS","London traffic","Hawaii sky cam","Saved routes","Airliners","Ferries","Transit","Traffic","News","Radar","Yosemite cam","Radio")
    groups={"Satellites":"weather","Science satellites":"science","Amateur satellites":"amateur"}
    choice=tk.StringVar(value=feeds[0])
    query=tk.StringVar()
    message=tk.StringVar(value="Select a feed and press Load")
    bar=ttk.Frame(win)
    bar.pack(fill="x")
    ttk.Combobox(bar,textvariable=choice,values=feeds,state="readonly",width=14).pack(side="left")
    events=queue.Queue()
    history=[]
    visible=[]
    current=[]
    player=None
    playing=False
    generation=0
    buttons={}
    def load():
        feed=choice.get()
        quality=high.get()
        where=center()
        def work():
            if feed=="Saved routes":return archive()
            if feed=="World AIS":return asyncio.run(ships(quality))
            if feed=="Terrain":return [terrain(*where,quality)]
            if feed=="London traffic":return london()
            if feed=="Street map":return [street_map(*where,quality)]
            if feed in groups:return list(catalogue(groups[feed]).items())
            if feed in ("Radar","Yosemite cam","Hawaii sky cam","Street map","Terrain"):return frames(feed,quality)
            if feed=="Radio":return [("FIP • Radio France","https://icecast.radiofrance.fr/fip-midfi.mp3")]
            return records(feed)
        submit(feed,work)
    def submit(feed,fn):
        detail.set("")
        message.set("Loading "+feed)
        buttons["load"].config(state="disabled")
        buttons["voice"].config(state="disabled")
        def worker():
            try:events.put((feed,fn(),None))
            except Exception as exc:events.put((feed,None,str(exc)))
        threading.Thread(target=worker,daemon=True).start()
    def poll():
        if not events.empty():
            feed,data,error=events.get_nowait()
            for b in buttons.values():b.config(state="normal")
            if error:message.set(feed+" unavailable: "+error[:90])
            elif feed=="Voice":
                command=data.strip()
                options={"satellites":"Satellites","weather":"Radar","trains":"Transit","ships":"Ferries","news":"News","radio":"Radio"}
                if command in options:choice.set(options[command]);load()
                elif command in ("zoom in","zoom out"):zoom(1 if command=="zoom in" else -1);message.set(command)
                else:message.set("Heard: "+(command or "nothing"))
            elif feed=="Saved routes":
                if data:
                    history[:]=data
                    index.config(to=max(1,len(history)-1))
                    index.set(0)
                    show(0)
                else:message.set("No recorded transport snapshots yet")
            else:
                stamp=dt.datetime.now(dt.timezone.utc)
                if feed in ("Ferries","Transit","Airliners","World AIS"):
                    try:archive(feed,data,stamp)
                    except (OSError,sqlite3.Error) as exc:detail.set("Archive unavailable: "+str(exc))
                history.append((feed,data,stamp))
                del history[:-(8 if high.get() else 3)]
                index.config(to=max(1,len(history)-1))
                index.set(len(history)-1)
                show(len(history)-1)
        win.after(200,poll)
    def show(i):
        nonlocal current
        if not history:return
        feed,data,stamp=history[min(int(float(i)),len(history)-1)]
        current=[feed,data,stamp]
        message.set(f'{feed} • retrieved {stamp:%Y-%m-%d %H:%M:%S UTC}')
        picture.configure(image="")
        picture.image=None
        detail.set("")
        refresh()
    def refresh(*_):
        visible.clear()
        listing.delete(0,"end")
        if not current:return
        feed,data,_=current
        for i,row in enumerate(data):
            name=f'Frame {i+1}' if feed in ("Radar","Yosemite cam","Hawaii sky cam","Street map","Terrain") else row[0]
            if query.get().lower() in name.lower():
                visible.append(row)
                listing.insert("end",name)
        if visible and feed in ("Radar","Yosemite cam","Hawaii sky cam","Street map","Terrain"):
            listing.selection_set(0)
            select()
    def select(*_):
        nonlocal player
        sel=listing.curselection()
        if not sel or not current:return
        row=visible[sel[0]]
        feed=current[0]
        if feed in ("Radar","Yosemite cam","Hawaii sky cam","Street map","Terrain"):
            picture.image=ImageTk.PhotoImage(row)
            picture.configure(image=picture.image)
        elif feed in groups:
            try:path=ground_track(row[1],current[2],120 if high.get() else 40)
            except ValueError as e:detail.set(str(e));return
            focus(row[0],path)
            detail.set("Predicted 110-minute ground track • selected snapshot time")
        elif feed=="Radio":
            if player and player.poll() is None:player.terminate()
            player=subprocess.Popen(["mpv","--no-video","--really-quiet",row[1]])
        else:
            detail.set(str(row[3]))
            if row[1] is not None:
                trail=[]
                for kind,rows,when in history:
                    if kind==feed and when<=current[2]:
                        trail.extend((r[1],r[2]) for r in rows if r[0]==row[0])
                focus(row[0],list(reversed(trail)) or [(row[1],row[2])])
    def replay():
        nonlocal generation,playing
        generation+=1
        playing=not playing
        token=generation
        def tick():
            if not playing or token!=generation:return
            if history:index.set((int(index.get())+1)%len(history))
            win.after(1400,tick)
        tick()
    watch=tk.BooleanVar(value=False)
    def refresh_live():
        if watch.get() and choice.get() in ("Ferries","Transit","Airliners","World AIS") and str(buttons["load"]["state"])=="normal":load()
        win.after(60000 if high.get() else 120000,refresh_live)
    ttk.Checkbutton(win,text="Refresh selected transport feed",variable=watch).pack()
    win.after(60000,refresh_live)
    def close():
        if player and player.poll() is None:player.terminate()
        win.destroy()
    buttons["load"]=ttk.Button(bar,text="Load / refresh",command=load)
    buttons["voice"]=ttk.Button(bar,text="Speak (3s)",command=lambda:submit("Voice",voice))
    for b in buttons.values():b.pack(side="left")
    ttk.Label(win,textvariable=message).pack(anchor="w")
    ttk.Label(win,text="Search loaded feed").pack(anchor="w")
    ttk.Entry(win,textvariable=query).pack(fill="x")
    query.trace_add("write",refresh)
    listing=tk.Listbox(win,width=56,height=10)
    listing.pack(fill="both",expand=True)
    listing.bind("<<ListboxSelect>>",select)
    detail=tk.StringVar()
    ttk.Label(win,textvariable=detail).pack()
    picture=ttk.Label(win)
    picture.pack()
    index=tk.Scale(win,from_=0,to=1,orient="horizontal",label="Session snapshots",command=show)
    index.pack(fill="x")
    ttk.Button(win,text="Play / pause history",command=replay).pack()
    win.protocol("WM_DELETE_WINDOW",close)
    poll()
    return win
