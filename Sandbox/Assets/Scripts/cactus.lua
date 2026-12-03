local scaleAnim = vec3.new(400.0, 460.0, 400.0)
local initialScale = vec3.new(400.0, 400.0, 400.0)
local m_Time = 0.0
local m_Speed = 0.005

local vel = -0.1

---@param self Mesh
function BeginPlay(self)
    self:SetVelocity(vec3.new(vel, 0.0, 0.0))

    initialScale = self:GetScale()

    self:SetRotation(vec3.new(
        rand_range(-10.0, 10.0),
        rand_range(-180.0, 180.0),
        180.0 + rand_range(-10.0, 10.0)
    ))

    self:AddPosition(vec3.new(0.0, rand_range(-15.0, 25.0), 0.0))

    self:SetColor(vec3.new(0.2, 0.9, 0.2))
end

---@param self Mesh
---@param dt number
function EventTick(self, dt)
    local dtSec = dt * 0.001
    m_Time = m_Time + (dt * m_Speed)
    local raw_factor = (math.sin(m_Time) + 1.0) * 0.5
    local smoothfactor = smoothstep(0.0, 1.0, raw_factor)

    self:SetScale(lerp_vec3(initialScale, scaleAnim, smoothfactor))

    vel = vel - (0.01 * dtSec)
    vel = clamp(vel, -2, -0.2)
    self:SetVelocity(vec3.new(vel, 0.0, 0.0))
end