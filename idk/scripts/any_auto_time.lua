-- Старый API

local l = game['l']
local s = l[Enum.PropertyID.SkyColor]
local h = l[Enum.PropertyID.SkyColor]

while true do
 coroutine.yield() -- <- Важно т.к. приложение может оборвать скрипт за долгое ожидание. Можно также использовать новую функцию wait
 local t = l[Enum.PropertyID.Time]+0.0001
 if t >= 1.0 then
  t = 0.0
 end
 l:setProperty(Enum.PropertyID.Time, t)
end