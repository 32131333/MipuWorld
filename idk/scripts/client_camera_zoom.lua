--[[

Зумирует камеру в зависимости от скролла

]]

local uis = game:findFirstChildWhichIsA('UserInputService')
local cam = game.PlayerCamera
cam.Distance = 0.0

SystemLog('Camera have changed !')

uis.onMouseWheel:connect(function (a)
  local d = cam.Distance
  d+=(-a*5)

  // Клампим, шобы далеко так не было
  if d < 0 then d = 0 end
  if d > 120 then d = 120 end
  
  cam:setProperty(Enum.PropertyID.Distance, d, true)
  -- [[
    Inst::setProperty(propid, value, lerping)
    
    - propid -> ID свойства из нумерации
    - value -> новое значение
    - lerping -> интерполировать свойство внутри системы своими нативными силами
  ]]
end)