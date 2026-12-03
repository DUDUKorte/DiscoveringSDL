local isOnGround = false

local maxSpeed = 0.5
local accel = 8.0
local friction = 12.0
local jumpForce = -1.8
local wasJumpPressed = false

local score = 0
local dead = false

---@param self Mesh
function BeginPlay(self)
    self:SetVelocity(vec3.new(0, 0, 0)) -- reseta velocidade pra previnir uns erros ai
    PlaySound("./Assets/Test.wav", 0.1)
    wasJumpPressed = false
end

---@param self Mesh
---@param dt number
function EventTick(self, dt)    
    if self:IsColliding() then
        ---@type CollisionHit[]
        local hits = self:GetHits()
        ---@type number, CollisionHit
        for _, hit in ipairs(hits) do
            if hit.other:GetName():find("Obstacle_") then
                dead = true
                self:SetHiddenInGame(true)
            end
        end
    end

    -- Converte dt de ms para segundos
    local dtSec = dt * 0.001

    -- ui
    if dead then
        Scene.UIBegin("Game Over! :(")
        Scene.UIText("Game Over! :(")
        if Scene.UIButton("Restart") then
            Scene.RestartGame()
        end
        Scene.UIEnd()
    end
    
    Scene.UIBegin("Player Score")
    if not dead then
        score = score + (1 * dtSec)
    end
    Scene.UIText("Score: " .. tostring(score))
    Scene.UIEnd()

    local hit = Physics.Raycast(self:GetPosition(), vec3.new(0, 1, 0), 100, self, false, false)
    isOnGround = hit.outHit

    -- Pulo
    local jumpPressed = (IsKeyPressed(Key.W) == 1 or IsKeyPressed(Key.Space) == 1)

    if jumpPressed and isOnGround and not wasJumpPressed and not dead then
        self:GetVelocity().y = jumpForce
        wasJumpPressed = true
    elseif not jumpPressed and wasJumpPressed then
        wasJumpPressed = false
        if self:GetVelocity().y < -0.3 then
            self:GetVelocity().y = -0.3
        end
    end


    -- Movimento suave com lerp (acelera segurando, desacelera soltando)
    local dir = IsKeyPressed(Key.D) - IsKeyPressed(Key.A)
    local vel = self:GetVelocity()
    local targetVel = vec3.new(dir * maxSpeed, vel.y, 0)

    local rate = (dir ~= 0) and accel or friction
    local t = clamp(rate * dtSec, 0.0, 1.0)

    if not dead then
        self:SetVelocity(lerp_vec3(vel, targetVel, t))
    end
end

---@param self Mesh
---@param key string
---@param isRepeat boolean
function EventInput(self, key, isRepeat)

end

---@param self Mesh
---@param xrel number
---@param yrel number
function EventMouseMotion(self, xrel, yrel)
    
end

---@param self Mesh
---@param button Mouse
---@param pressed boolean
function EventMouseButton(self, button, pressed)
    
end
