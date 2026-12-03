local scaleAnim = vec3.new(400.0, 460.0, 400.0)
local initialScale = vec3.new(400.0, 400.0, 400.0)
local m_Time = 0.0
local m_Speed = 0.5

local initialColor = vec3.new(0.9, 0.9, 0.2)
local colorAnim = vec3.new(0.5, 0.5, 0.5)

local initialPos = vec3.new(0.0, 0.0, 0.0)
local posAnim = vec3.new(0.0, 10.0, 0.0)

local initialLight = vec3.new(1.0, 1.0, 0.4)
local lightAnim = vec3.new(0.2, 0.2, 0.8)

local initialIntensity = 1.0
local intensityAnim = 0.5

local initialSkyColor = vec3.new(0.3, 0.8, 0.9)
local skyColorAnim = vec3.new(0.1, 0.15, 0.15)

local function lerp(a, b, t)
    return a + (b - a) * t
end

---@param self MeshLight
function BeginPlay(self)
    initialScale = self:GetScale()
    --initialColor = self:GetColor()
    initialPos = self:GetPosition()
    --initialLight = self:GetLightColor()

    scaleAnim = vec3.new(
        initialScale.x + 10,
        initialScale.y + 10,
        initialScale.z + 10
    )

    posAnim = vec3.new(
        initialPos.x - 1900,
        initialPos.y - 140,
        initialPos.z
    )
end

---@param self MeshLight
---@param dt number
function EventTick(self, dt)
    local dtSec = dt * 0.001
    m_Time = m_Time + (dtSec * m_Speed)

    local raw_factor = (math.sin(m_Time) + 1.0) * 0.5
    local smoothfactor = smoothstep(0.0, 1.0, raw_factor)


    self:SetScale(lerp_vec3(initialScale, scaleAnim, smoothfactor))
    self:SetColor(lerp_vec3(initialColor, colorAnim, smoothfactor))
    self:SetPosition(lerp_vec3(initialPos, posAnim, smoothfactor))
    SetBGColor(lerp_vec3(initialSkyColor, skyColorAnim, smoothfactor))

    self:SetLightColor(lerp_vec3(initialLight, lightAnim, smoothfactor))
    self:SetIntensity(lerp(initialIntensity, intensityAnim, smoothfactor))
end

---@param self MeshLight
---@param key string
---@param isRepeat boolean
function EventInput(self, key, isRepeat)
    
end

---@param self MeshLight
---@param xrel number
---@param yrel number
function EventMouseMotion(self, xrel, yrel)
    
end

---@param self MeshLight
---@param button Mouse
---@param pressed boolean
function EventMouseButton(self, button, pressed)
    
end