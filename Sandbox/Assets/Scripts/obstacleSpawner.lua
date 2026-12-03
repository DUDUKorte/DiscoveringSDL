local spawnedObstacles = {}
local quantity = 10

local spawnPos = vec3.new(2050.0, 755.0, 0.0)

local lastTime = 0
local time = 0
local vel = -0.2

---@param self BaseMesh
function BeginPlay(self)

    spawnPos = self:GetPosition()

    local obstacle = Scene.SpawnMesh(
            "Obstacle_",
            "./Assets/sphere.obj",
            spawnPos,
            "./Assets/Scripts/obstacle.lua"
        )

end

---@param self BaseMesh
---@param dt number
function EventTick(self, dt)
    local dtSec = dt * 0.001
    time = time + dtSec

    vel = vel - (0.01 * dtSec)
    vel = clamp(vel, -2, -0.2)

    if (time - lastTime) > rand_range(2.0, 10.0) then
        local randFactor = vec3.new(rand_range(-80.0, 80.0), 0.0, rand_range(-80.0, 80.0))
        local newSpawnPos = spawnPos + randFactor

        -- Diferentes spawns Aqui

        local obstacle = Scene.SpawnMesh(
            "Obstacle_",
            "./Assets/sphere.obj",
            newSpawnPos,
            "./Assets/Scripts/obstacle.lua"
        )

        obstacle:GetScript():InitialVel(vel)
        local chance = rand_range(0.0, 1.0)

        if chance < 0.5 then
            obstacle:GetScript():SetFloating()
        end

        lastTime = time
    end

end