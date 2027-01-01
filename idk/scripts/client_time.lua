--[[ 

Изменение времени мира по управлению с клавиатуры
Используется взаимодействие с событиями и с самим UserInputService

Переписан на момент 01.01.2027, 

 ]]

local lighting = game:findFirstChildWhichIsA('Lighting')
local uis = game:findFirstChildWhichIsA('UserInputService')

local time_k = 0.01
local d_k = 10

uis.onKeyInput:connect(function (key, active, is_repeat)
  if (key == Enum.KeyCode.Key_K or key == Enum.KeyCode.Key_L) and active then
    t = lighting.Time

    if key == Enum.KeyCode.Key_K then
      t -= time_k
   else
      t += time_k
   end

   lighting.Time = t
  end


  if (key == Enum.KeyCode.Key_I or key == Enum.KeyCode.Key_O) and active then
   -- Угол наклона солнца. Сломанный параметр
   n = lighting.WorldLightHeadingDegrees

   if key == Enum.KeyCode.Key_O then
     n -= d_k 
  else 
    n += d_k
  end

  lighting.WorldLightHeadingDegrees = n 
 end
end)