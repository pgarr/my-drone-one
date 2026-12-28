#!/usr/bin/env python3
"""Failsafe / sequence test for my-drone-one. Connect the laptop to the drone AP first."""
import asyncio

import websockets

URL = "ws://192.168.4.1/ws"
PERIOD = 0.02  # 50 Hz


async def stream(ws, seq, seconds, throttle):
    for _ in range(int(seconds / PERIOD)):
        seq += 1
        await ws.send(f"{seq},{throttle},0,0,0,0")
        await asyncio.sleep(PERIOD)
    return seq


async def main():
    async with websockets.connect(URL) as ws:
        print("1) 30 s stream: expect FS 0, late 0")
        seq = await stream(ws, 0, 30, 100)

        print("2) 2 s silence: expect FS 1")
        await asyncio.sleep(2)

        print("3) 2 s of old frames: expect FS 1, 'bad' grows")
        for _ in range(100):
            await ws.send("1,900,0,0,0,0")
            await asyncio.sleep(PERIOD)

        print("4) 3 s stream: expect FS 0, thr 200")
        await stream(ws, seq, 3, 200)

        print("5) close: expect FS 1")


asyncio.run(main())
