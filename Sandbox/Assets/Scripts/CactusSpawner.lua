local spawnedCactus = {}
local quantity = 10

local initialPos = vec3.new(2050.0, 755.0, 150.0)

---@param self Mesh
function BeginPlay(self)
    initialPos = self:GetPosition()
    for i = 1, quantity do
        local randFactor = vec3.new(rand_range(-80.0, 80.0), 0.0, rand_range(-80.0, 80.0))
        local spawnPos = initialPos + randFactor
        initialPos.x = initialPos.x + rand_range(80.0, 250.0)

        local cactus = Scene.SpawnMesh(
            "Cactus_" .. i,
            "./Assets/cactus.obj",
            spawnPos,
            "./Assets/Scripts/cactus.lua"
        )
        cactus:SetScale(vec3.new(400.0, 400.0, 400.0))
        cactus:SetCollision(false)

        table.insert(spawnedCactus, cactus)
    end
end

---@param self Mesh
---@param dt number
function EventTick(self, dt)
    for _, cactus in ipairs(spawnedCactus) do
        local pos = cactus:GetPosition()
        if pos.x < -1100.0 then
            pos.x = self:GetPosition().x
            cactus:SetPosition(pos)
        end
    end
end
