-- Создает падающий предмет

local p = Instance.new('MeshPart')

p.Asset = 'asset://chair.glb'
p.CFrame = CFrame.new(0.0, 120.0, 0.0)
p.Color = Color4.new(255, 255, 255)
p.Size = Vec3.new(2.0, 2.0, 2.0)

SystemLog('Createw nw part')

game.World:appendChild(p)