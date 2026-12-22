-- Cargo Push: move the blue player and deliver all three orange crates.
local speed = 4.2
local crates = {}
local markers = {}
local trophy
local won = false
local previousCount = -1

function onStart()
  for i = 1, 3 do
    crates[i] = getTransform(getEntity("Cargo " .. i))
    markers[i] = getTransform(getEntity("Progress " .. i))
  end
  trophy = getTransform(getEntity("Victory"))
  print("Cargo Push - WASD: push all three orange crates into the green bay.")
end

local function movePlayer()
  local x, z = 0, 0
  if input.isDown("W") then z = z - 1 end
  if input.isDown("S") then z = z + 1 end
  if input.isDown("A") then x = x - 1 end
  if input.isDown("D") then x = x + 1 end

  local length = math.sqrt(x * x + z * z)
  if length > 0 then
    x = x / length * speed
    z = z / length * speed
  end

  -- Kinematic bodies are explicitly controlled. Keep the player within the walls.
  local px, pz = transform.x, transform.z
  if px < -7.3 then transform.x = -7.3 end
  if px > 7.3 then transform.x = 7.3 end
  if pz < -5.3 then transform.z = -5.3 end
  if pz > 5.3 then transform.z = 5.3 end
  if (px <= -7.3 and x < 0) or (px >= 7.3 and x > 0) then x = 0 end
  if (pz <= -5.3 and z < 0) or (pz >= 5.3 and z > 0) then z = 0 end

  setVelocity(self, x, 0, z)
end

local function inBay(crate)
  return crate.x >= 2.45 and crate.x <= 7.1
     and crate.z >= -5.6 and crate.z <= -2.0
     and crate.y >= -0.2 and crate.y <= 1.6
end

function onUpdate(dt)
  if won then return end

  movePlayer()

  local count = 0
  for i, crate in ipairs(crates) do
    local delivered = inBay(crate)
    if delivered then count = count + 1 end
    markers[i].y = delivered and 0.26 or -2.0
  end

  if count ~= previousCount then
    print("Cargo Push - delivered " .. count .. "/3")
    previousCount = count
  end

  if count == 3 then
    won = true
    setVelocity(self, 0, 0, 0)
    trophy.y = 1.2
    print("Cargo Push - all crates delivered! You win. Reload the scene to play again.")
  end
end
