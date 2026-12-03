local vel = -0.2
local floating = false

local yBase = 0.0

local rotAcc = 0.0

---@param self Mesh
function BeginPlay(self)
    self:SetVelocity(vec3.new(vel, 0, 0))
    self:SetScale(vec3.new(35.0, 35.0, 35.0))
    self:SetColor(vec3.new(0.13, 0.87, 0))
    self:SetCollision(true)
    self:SetTickEnabled(true)
    yBase = self:GetPosition().y
end

---@param self Mesh
---@param dt number
function EventTick(self, dt)
    local dtSec = dt * 0.001

    self:AddPosition(self:GetVelocity() * dtSec)
    self:AddRotation(vec3.new(0.0, 0.0, rotAcc))

    vel = vel - (0.01 * dtSec)
    vel = clamp(vel, -2, -0.2)

    if self:GetPosition().x < -1500.0 then
        self:Destroy()
    end

    if floating then
        local amplitude = 100.0
        local newY = (yBase - amplitude) + (math.sin(self:GetPosition().x * 0.01) * amplitude)
        self:SetPosition(vec3.new(self:GetPosition().x, newY, self:GetPosition().z))
    end

    rotAcc = rotAcc + (0.1 * vel)
    self:SetVelocity(vec3.new(vel, 0, 0))
end

---@param nvel number
---@param self Mesh
function InitialVel(self, nvel)
    vel = nvel
end

function SetFloating(self)
    floating = true
end
