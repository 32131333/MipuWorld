SystemLog('MipuWorld tick per second rater :D')

local t = 0
local tcks = 0 

while true do
 t = t+coroutine.yield()
 tcks = tcks+1
 if t > 1 then
  t = 0
  SystemLog(tostring(tcks) .. ' TPS')
  tcks = 0
 end
end