-- Старый API

local l = Instance.new(Enum.InstanceClassID.Part)

local li = Instance.new(Enum.InstanceClassID.PointLight)
li[Enum.PropertyID.Radius] = 60
li[Enum.PropertyID.Intensity] = 0
l[Enum.PropertyID.Anchored] = true


l[Enum.PropertyID.CFrame] = CFrame.new(50.0, 10.0, 0.0)
l[Enum.PropertyID.Size] = Vec3.new(20.0, 20.0, 20.0)

l.touched:connect(function (p,a)
  local rnd = Color4.new(math.random()*255, math.random()*255, math.random()*255, 255)
  l[Enum.PropertyID.Color] = rnd
  li[Enum.PropertyID.Color] = rnd
  l[Enum.PropertyID.Emissive] = 1.0
  li[Enum.PropertyID.Intensity] = 1.0
end)

l[Enum.PropertyID.CanCollide] = false

l:appendChild(li)
game.World:appendChild(l)

while true do
 wait(0.5)
 a = l[Enum.PropertyID.Emissive]
 a = a-0.1
 if a>0 then
  l[Enum.PropertyID.Emissive] = a
  li[Enum.PropertyID.Intensity] = a
 end
end