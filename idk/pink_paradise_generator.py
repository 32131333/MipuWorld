# d32131333
# Написан 17.05.2026
# В основном написан для теста разных сцен, нежели для полноценной игры

import os
# Защита от перезаписи
if os.path.exists("./dream.json"):
    a = input("File dream.json is exists. Do you want rewrite this? Y/N (N):\n")
    if not a.lower().startswith("y"): quit()

import json, random, colorsys

# Генерация Dream-мира на этакую тематику
themecolor = "#ffa3eb"
result = {
  "ClassName": "Game",
  "Properties": {
    "Name": "game(auto-generated)"
  },
  "Children": [
    {
      "ClassName": "Lightning",
      "Properties": {
        "Brightness": 1.0,
        "FogColor": themecolor,
        "FogEnabled": True,
        "FogEnd": 1000.0,
        "FogStart": 400.0,
        "Name": "Lightning",
        "SkyColor": themecolor,
        "HorizonColor": themecolor, # Для совместимости я просто оставлю, как есть
        "OutdoorAmbient": 0.90,
        "Time": 0.3,
        "WorldLightHeadingDegrees": 45
      }
    }
  ]
}
world = {
    "ClassName": "World",
    "Properties": {
        "Name": "World",
        "Gravity": "v:0.0,-3.0,0.0"
    },
    "Children": [
        #{
        #    "ClassName": "Part",
        #    "Properties": {
        #        "CFrame": "cf:0.0,-15.0,0.0;0.0,0.0,0.0",
        #        "Size": "v:1024.0,-30.0,1024.0",
        #        "Color": "#ffffff00",
        #        "Name": "Invisible Plate",
        #        "Anchored": True
        #    }
        #}
    ]
}
result["Children"].append(world)


# Генерация рандомных партов (но вообще, облачков)
def generate_random_cloud(n):
    part = {
        "ClassName": "Part",
        "Properties": {
            "Name": f"cloud{n if n else ' idk'} :3",
            "Anchored": True,
            "Size": "v:" +
                        str(max(round(random.random() * 150, 3), 60.0)) + "," +
                        str(max(round(random.random() * 35, 3), 10.0)) + "," +
                        str(max(round(random.random() * 150, 3), 60.0)),
            "CFrame": "cf:" + 
                        str(round(random.random() * 1024 -512, 3)) + "," +
                        str(round(5 + random.random() * 20, 3)) + "," +
                        str(round(random.random() * 1024 -512, 3)) + ";" +
                        "0.0," +
                        "0.0," + #str(round(random.random() * 180 - 360, 3)) + "," +
                        "0.0",
            "Color": ""
        },
        "Children": [] # Детей не должно быть, поэтому оставляем пустой массив
    }

    # Буду генерировать рандомный цвет по HSV
    # Но для этого сначала нужно преобразовать из RGB в HSV
    # Основным цветом пусть будет переменная themecolor из начала скрипта
    
    r = int(themecolor[1:3], 16) / 255
    g = int(themecolor[3:5], 16) / 255
    b = int(themecolor[5:7], 16) / 255

    h,s,v = colorsys.rgb_to_hsv(r,g,b)
    # Будем двигать s (который вроде означает saturation, или насыщенность)
    s = max(0.05, (s-random.random()*0.5)) + ((0.5 - random.random()) * 0.2)

    # А теперь обратно
    r,g,b = colorsys.hsv_to_rgb(h,s,v)
    # Прозрачность
    a = max(0.4, round(random.random(), 3))

    # Крч и теперь в HEX
    part["Properties"]["Color"] = (
            "#" +
                hex(min(round(r*255), 255))[2:].zfill(2)[0:2] +
                hex(min(round(g*255), 255))[2:].zfill(2)[0:2] +
                hex(min(round(b*255), 255))[2:].zfill(2)[0:2] +
                hex(min(round(a*255), 255))[2:].zfill(2)[0:2]
    )
    
    # Всё, надеюсь, парт готов, теперь нужно его запихать в мир
    world["Children"].append(part)



for n in range(100):
    generate_random_cloud(n)

# Осталось записать файл
with open("dream.json", "w+") as f:
    f.write(json.dumps(result, indent=2))
