import asyncio
import aiohttp
import random

async def main():
    faults = [
        {
            "id": 7340,
            "obj": 2,
            "status": 1
        },
        {
            "id": 4600,
            "obj": 2,
            "status": 1
        },
        {
            "id": 4610,
            "obj": 5,
            "status": 1
        },
        {
            "id": 4620,
            "obj": 1,
            "status": 1
        },
        {
            "id": 3020,
            "obj": 2,
            "status": 1
        },
        {
            "id": 4300,
            "obj": 2,
            "status": 1
        },
        {
            "id": 4380,
            "obj": 3,
            "status": 1
        }
    ]



    async with aiohttp.ClientSession() as session:
        while True:
            print("故障注入开始：")

            fault = random.choice(faults)

            try:
                async with session.post("http://172.16.30.42:8765/fm", json = fault) as resp:
                    data = await resp.json()
                    print(data)

            except Exception as e:
                print("error:", e)

            # await asyncio.sleep(1)
            try:
                reset = {**fault, "status": 0}
                async with session.post("http://172.16.30.42:8765/fm", json = reset) as resp:
                    data = await resp.json()
                    print(data)

            except Exception as e:
                print("error:", e)

            # await asyncio.sleep(1)



asyncio.run(main())

