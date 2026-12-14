---@meta

-- ==========================================
-- MATEMÁTICA (GLM)
-- ==========================================

---@class vec2
---@field x number
---@field y number
---@operator add(vec2): vec2
---@operator sub(vec2): vec2
---@operator unm: vec2
---@operator mul(number|vec2): vec2
---@operator div(number): vec2
vec2 = {}

---@overload fun(): vec2
---@overload fun(scalar: number): vec2
---@param x number
---@param y number
---@return vec2
function vec2.new(x, y) end

---@return number
function vec2:length() end

---@return vec2
function vec2:normalize() end

---@param other vec2
---@return number
function vec2:dot(other) end

---@param other vec2
---@return number
function vec2:distance(other) end

---@class vec3
---@field x number
---@field y number
---@field z number
---@operator add(vec3): vec3
---@operator sub(vec3): vec3
---@operator unm: vec3
---@operator mul(number|vec3): vec3
---@operator div(number): vec3
vec3 = {}

---@overload fun(): vec3
---@overload fun(scalar: number): vec3
---@param x number
---@param y number
---@param z number
---@return vec3
function vec3.new(x, y, z) end

---@return number
function vec3:length() end

---@return vec3
function vec3:normalize() end

---@param other vec3
---@return number
function vec3:dot(other) end

---@param other vec3
---@return vec3
function vec3:cross(other) end

---@param other vec3
---@return number
function vec3:distance(other) end

---@param a vec3
---@param b vec3
---@param t number
---@return vec3
function lerp_vec3(a, b, t) end

---@param a number
---@param b number
---@param t number
---@return number
function lerp(a, b, t) end

---@param edge0 number
---@param edge1 number
---@param x number
---@return number
function smoothstep(edge0, edge1, x) end

---@param val number
---@param minVal number
---@param maxVal number
---@return number
function clamp(val, minVal, maxVal) end

---@param current number
---@param target number
---@param maxDelta number
---@return number
function move_towards(current, target, maxDelta) end

---@param degrees number
---@return number
function deg_to_rad(degrees) end

---@param radians number
---@return number
function rad_to_deg(radians) end

---@param v vec3
---@param degrees number
---@return vec3
function rotate_x(v, degrees) end

---@param v vec3
---@param degrees number
---@return vec3
function rotate_y(v, degrees) end

---@param v vec3
---@param degrees number
---@return vec3
function rotate_z(v, degrees) end

---@param minVal number
---@param maxVal number
---@return number
function rand_range(minVal, maxVal) end

---@param minVal integer
---@param maxVal integer
---@return integer
function rand_int(minVal, maxVal) end

-- ==========================================
-- ENUMS DE COMPONENTES
-- ==========================================

---@enum LightType
LightType = {
    Directional = 0,
    Point = 1,
}

---@enum CollisionChannel
CollisionChannel = {
    WorldStatic = 0,
    PlayerMesh = 1,
    TriggerMesh = 2,
}

-- ==========================================
-- COMPONENTES E FÍSICA
-- ==========================================

---@class Transform
---@field Position vec3
---@field Rotation vec3
---@field Scale vec3
Transform = {}

---@class Material
---@field Ambient number
---@field Diffuse number
---@field Specular number
---@field Shininess number
---@field BaseColor vec3
---@field AffectedByLights boolean
Material = {}

---@class CollisionHit
---@field other Entity|nil
---@field normal vec3
---@field penetration number
---@field channel CollisionChannel
CollisionHit = {}

---@class RaycastHit
---@field outHit boolean
---@field distance number
---@field impactPoint vec3
---@field normal vec3
---@field other Entity|nil
RaycastHit = {}

-- ==========================================
-- ENTITY (ECS - EnTT)
-- ==========================================

---@class Entity
Entity = {}

-- Atributos principais
---@return boolean
function Entity:IsValid() end
---@return integer
function Entity:GetID() end
---@return string
function Entity:GetName() end
---@param name string
function Entity:SetName(name) end
function Entity:Destroy() end

-- Checagem e adição de componentes
---@return boolean
function Entity:HasMesh() end
---@return boolean
function Entity:HasMaterial() end
---@return boolean
function Entity:HasLight() end
---@return boolean
function Entity:HasPhysics() end
---@return boolean
function Entity:HasScript() end
function Entity:AddMesh() end
function Entity:AddMaterial() end
function Entity:AddLight() end
function Entity:AddPhysics() end

-- Mesh, Visibilidade e Script flags
---@return boolean
function Entity:GetHiddenInGame() end
---@param hidden boolean
function Entity:SetHiddenInGame(hidden) end
---@return boolean
function Entity:GetVisible() end
---@param visible boolean
function Entity:SetVisible(visible) end
---@return boolean
function Entity:GetTickEnabled() end
---@param enabled boolean
function Entity:SetTickEnabled(enabled) end
---@return boolean
function Entity:GetInputEnabled() end
---@param enabled boolean
function Entity:SetInputEnabled(enabled) end

-- Transform
---@return Transform
function Entity:GetTransform() end
---@return vec3
function Entity:GetPosition() end
---@param pos vec3
function Entity:SetPosition(pos) end
---@param delta vec3
function Entity:AddPosition(delta) end
---@return vec3
function Entity:GetRotation() end
---@param rot vec3
function Entity:SetRotation(rot) end
---@param delta vec3
function Entity:AddRotation(delta) end
---@return vec3
function Entity:GetScale() end
---@param scale vec3
function Entity:SetScale(scale) end
---@return vec3
function Entity:GetForward() end
---@return vec3
function Entity:GetRight() end
---@return vec3
function Entity:GetUp() end
---@return vec3
function Entity:GetWorldCenter() end

-- Física e Colisão
---@return vec3
function Entity:GetVelocity() end
---@param vel vec3
function Entity:SetVelocity(vel) end
---@param delta vec3
function Entity:AddVelocity(delta) end
---@return boolean
function Entity:GetCollision() end
---@param enabled boolean
function Entity:SetCollision(enabled) end
---@return boolean
function Entity:GetSimulatePhysics() end
---@param sim boolean
function Entity:SetSimulatePhysics(sim) end
---@return CollisionChannel
function Entity:GetCollisionChannel() end
---@param channel CollisionChannel
function Entity:SetCollisionChannel(channel) end
---@param offset vec3
function Entity:SetBoxOffset(offset) end
---@param scale vec3
function Entity:SetBoxScale(scale) end
---@param show boolean
function Entity:SetShowDebugBox(show) end
---@return boolean
function Entity:IsColliding() end
---@return CollisionHit[]
function Entity:GetHits() end

-- Material e OBJ
---@return vec3
function Entity:GetColor() end
---@param color vec3
function Entity:SetColor(color) end
---@return Material
function Entity:GetMaterial() end
---@return boolean
function Entity:GetAffectedByLights() end
---@param affected boolean
function Entity:SetAffectedByLights(affected) end
---@return string
function Entity:GetObj() end
---@param path string
function Entity:SetObj(path) end

-- Luz
---@param color vec3
function Entity:SetLightColor(color) end
---@return vec3
function Entity:GetLightColor() end
---@param intensity number
function Entity:SetIntensity(intensity) end
---@return number
function Entity:GetIntensity() end
---@param maxDist number
function Entity:SetMaxDistance(maxDist) end
---@return number
function Entity:GetMaxDistance() end
---@param type LightType
function Entity:SetLightType(type) end
---@return LightType
function Entity:GetLightType() end

-- Script
---@return table|nil
function Entity:GetScript() end
---@return string
function Entity:GetScriptPath() end

-- ==========================================
-- PHYSICS
-- ==========================================

Physics = {}

---@param origin vec3
---@param dir vec3
---@param maxDist number
---@param ignore? Entity|nil
---@param debug? boolean
---@param ignoreCol? boolean
---@return RaycastHit
function Physics.Raycast(origin, dir, maxDist, ignore, debug, ignoreCol) end

-- ==========================================
-- CAMERA
-- ==========================================

Camera = {}

---@return vec3
function Camera.GetPos() end
---@param pos vec3
function Camera.SetPos(pos) end
---@param delta vec3
function Camera.AddPos(delta) end
---@return number
function Camera.GetPitch() end
---@return number
function Camera.GetYaw() end
---@return vec2
function Camera.GetRot() end
---@param pitch number
---@param yaw number
function Camera.SetRot(pitch, yaw) end
---@return vec3
function Camera.GetForward() end
---@return vec3
function Camera.GetRight() end
---@return vec3
function Camera.GetForwardFlat() end
---@return number
function Camera.GetOrthoSize() end
---@param size number
function Camera.SetOrthoSize(size) end
---@return boolean
function Camera.IsPerspective() end
---@param persp boolean
function Camera.SetPerspective(persp) end

-- ==========================================
-- SCENE & UI
-- ==========================================

Scene = {}

---@param name string
---@return Entity|nil
function Scene.FindByName(name) end

---@param name string
---@return Entity[]
function Scene.FindAllByName(name) end

---@return Entity[]
function Scene.GetAll() end

---@param name string
---@return Entity
function Scene.CreateEntity(name) end

---@param entity Entity
function Scene.DestroyEntity(entity) end

function Scene.RestartGame() end

---@param name string
---@param objPath string
---@param pos vec3
---@param scriptPath? string
---@return Entity
function Scene.SpawnMesh(name, objPath, pos, scriptPath) end

---@param name string
---@param pos vec3
---@param color vec3
---@param intensity number
---@param type? LightType
---@return Entity
function Scene.SpawnLight(name, pos, color, intensity, type) end

---Chamar funções UI apenas dentro de EventUI(self)!
---@param name string
---@return boolean
function Scene.UIBegin(name) end

---@param text string
function Scene.UIText(text) end

---@param text string
---@return boolean
function Scene.UIButton(text) end

function Scene.UISameLine() end
function Scene.UISeparator() end

---@param label string
---@param value boolean
---@return boolean newValue, boolean changed
function Scene.UICheckbox(label, value) end

---@param label string
---@param value number
---@param minVal number
---@param maxVal number
---@return number newValue, boolean changed
function Scene.UISliderFloat(label, value, minVal, maxVal) end

function Scene.UIEnd() end

-- ==========================================
-- EDITOR, INPUT, TEMPO E ÁUDIO
-- ==========================================

---@param color vec3
function SetBGColor(color) end
---@return vec3
function GetBGColor() end
---@param color vec3
function SetAmbientLight(color) end
---@return vec3
function GetAmbientLight() end
---@param hide boolean
function SetHideCursor(hide) end
---@return integer
function GetWindowWidth() end
---@return integer
function GetWindowHeight() end
---@return number
function GetTime() end

---@param key Key
---@return boolean
function IsKeyPressed(key) end

---@param positiveKey Key
---@param negativeKey Key
---@return number axis -1.0, 0.0 ou 1.0
function GetKeyAxis(positiveKey, negativeKey) end

---@param button Mouse
---@return boolean
function IsMousePressed(button) end

---@return vec2
function GetMousePos() end

---@param path string
---@param gain? number
function PlaySound(path, gain) end

---@enum Key
Key = {
    W = 0, A = 0, S = 0, D = 0, Q = 0, E = 0, R = 0, F = 0, C = 0, X = 0, Z = 0,
    Num0 = 0, Num1 = 0, Num2 = 0, Num3 = 0, Num4 = 0,
    Num5 = 0, Num6 = 0, Num7 = 0, Num8 = 0, Num9 = 0,
    Space = 0, Enter = 0, Backspace = 0,
    Shift = 0, Ctrl = 0, Alt = 0, Tab = 0, Escape = 0,
    Up = 0, Down = 0, Left = 0, Right = 0,
    F1 = 0, F2 = 0, F3 = 0, F4 = 0, F5 = 0, F6 = 0, F7 = 0, F8 = 0,
}

---@enum Mouse
Mouse = {
    Left = 1,
    Middle = 2,
    Right = 3,
}

-- ==========================================
-- LOGS
-- ==========================================

Log = {}
---@param msg string
function Log.Trace(msg) end
---@param msg string
function Log.Info(msg) end
---@param msg string
function Log.Warn(msg) end
---@param msg string
function Log.Error(msg) end

-- ==========================================
-- CALLBACKS DO SCRIPT (implemente no seu .lua)
-- ==========================================

---Chamado uma vez quando o jogo inicia ou a entidade é spawnada.
---@param self Entity
function BeginPlay(self) end

---Chamado todo frame enquanto TickEnabled = true.
---@param self Entity
---@param dt number
function EventTick(self, dt) end

---Chamado na fase de ImGui (use Scene.UI* aqui dentro).
---@param self Entity
function EventUI(self) end

---Chamado quando uma tecla é pressionada (InputEnabled = true).
---@param self Entity
---@param keyName string
---@param isRepeat boolean
function EventInput(self, keyName, isRepeat) end

---Chamado quando uma tecla é solta (InputEnabled = true).
---@param self Entity
---@param keyName string
function EventKeyUp(self, keyName) end

---Chamado ao mover o mouse (InputEnabled = true).
---@param self Entity
---@param xrel number
---@param yrel number
function EventMouseMotion(self, xrel, yrel) end

---Chamado ao pressionar/soltar botão do mouse (InputEnabled = true).
---@param self Entity
---@param button integer
---@param isPressed boolean
function EventMouseButton(self, button, isPressed) end

---Chamado ao rolar o scroll do mouse (InputEnabled = true).
---@param self Entity
---@param scrollY number
function EventMouseWheel(self, scrollY) end

---Chamado imediatamente antes da entidade ser destruída.
---@param self Entity
function OnDestroy(self) end
