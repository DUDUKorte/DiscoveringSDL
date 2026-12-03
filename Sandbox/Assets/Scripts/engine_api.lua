---@meta

-- ============================================================================
-- MATEMÁTICA & GLM::VEC3
-- ============================================================================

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

-- ============================================================================
-- STRUCTS (TRANSFORM, MATERIAL, FÍSICA)
-- ============================================================================

---@class Transform
---@field Position vec3
---@field Rotation vec3
---@field Scale vec3
Transform = {}

---@class Material
---@field ambientReflection number
---@field diffuse number
---@field specular number
---@field specular_brightness number
---@field baseColor vec3
Material = {}

---@class CollisionHit
---@field other BaseMesh
---@field normal vec3
---@field penetration number
CollisionHit = {}

---@class RaycastHit
---@field outHit boolean
---@field distance number
---@field impactPoint vec3
---@field normal vec3
---@field other BaseMesh|nil
RaycastHit = {}

-- ============================================================================
-- MESHES
-- ============================================================================

---@class BaseMesh
BaseMesh = {}

---@return string
function BaseMesh:GetName() end
---@param name string
function BaseMesh:SetName(name) end
function BaseMesh:Destroy() end
---@return boolean
function BaseMesh:GetHiddenInGame() end
---@param hidden boolean
function BaseMesh:SetHiddenInGame(hidden) end
---@return boolean
function BaseMesh:GetTickEnabled() end
---@param enabled boolean
function BaseMesh:SetTickEnabled(enabled) end
---@return boolean
function BaseMesh:GetInputEnabled() end
---@param enabled boolean
function BaseMesh:SetInputEnabled(enabled) end

---@return Transform
function BaseMesh:GetTransform() end
function BaseMesh:MarkDirty() end
---@return vec3
function BaseMesh:GetPosition() end
---@param pos vec3
function BaseMesh:SetPosition(pos) end
---@param delta vec3
function BaseMesh:AddPosition(delta) end
---@return vec3
function BaseMesh:GetRotation() end
---@param rot vec3
function BaseMesh:SetRotation(rot) end
---@param delta vec3
function BaseMesh:AddRotation(delta) end
---@return vec3
function BaseMesh:GetScale() end
---@param scl vec3
function BaseMesh:SetScale(scl) end
---@return vec3
function BaseMesh:GetWorldCenter() end

---@return vec3
function BaseMesh:GetVelocity() end
---@param vel vec3
function BaseMesh:SetVelocity(vel) end
---@param delta vec3
function BaseMesh:AddVelocity(delta) end
---@return boolean
function BaseMesh:GetGravity() end
---@param gravity boolean
function BaseMesh:SetGravity(gravity) end
---@return boolean
function BaseMesh:GetCollision() end
---@param col boolean
function BaseMesh:SetCollision(col) end
---@return boolean
function BaseMesh:GetSimulatePhysics() end
---@param sim boolean
function BaseMesh:SetSimulatePhysics(sim) end
---@return boolean
function BaseMesh:IsColliding() end
---@return CollisionHit[]
function BaseMesh:GetHits() end

---@return vec3
function BaseMesh:GetColor() end
---@param color vec3
function BaseMesh:SetColor(color) end
---@return Material
function BaseMesh:GetMaterial() end
---@param mat Material
function BaseMesh:SetMaterial(mat) end
---@param path string
function BaseMesh:SetObj(path) end
---@return table|nil
function BaseMesh:GetScript() end

---@class Mesh : BaseMesh
Mesh = {}

---@class MeshLight : Mesh
MeshLight = {}

---@param color vec3
function MeshLight:SetLightColor(color) end
---@return vec3
function MeshLight:GetLightColor() end
---@param intensity number
function MeshLight:SetIntensity(intensity) end
---@return number
function MeshLight:GetIntensity() end

-- ============================================================================
-- SISTEMAS (PHYSICS, CAMERA, SCENE, LOG, HUD)
-- ============================================================================

Physics = {}

---@param origin vec3
---@param dir vec3
---@param maxDist number
---@param ignore? BaseMesh
---@param debug? boolean
---@param ignoreCol? boolean
---@return RaycastHit
function Physics.Raycast(origin, dir, maxDist, ignore, debug, ignoreCol) end

Camera = {}

---@return vec3
function Camera.GetPos() end
---@param pos vec3
function Camera.SetPos(pos) end
---@return number
function Camera.GetPitch() end
---@return number
function Camera.GetYaw() end
---@param pitch number
---@param yaw number
function Camera.SetRot(pitch, yaw) end
---@return vec3
function Camera.GetForward() end
---@return vec3
function Camera.GetForwardFlat() end
---@return vec3
function Camera.GetRight() end

Scene = {}

---@param name string
---@return BaseMesh|nil
function Scene.FindByName(name) end
---@return BaseMesh[]
function Scene.GetAll() end
---@param color vec3
function Scene.SetBGColor(color) end
---@param name string
---@param objPath string
---@param pos vec3
---@param scriptPath? string
---@return Mesh
function Scene.SpawnMesh(name, objPath, pos, scriptPath) end
---@param name string
function Scene.UIBegin(name) end
---@param text string
function Scene.UIText(text) end
---@param text string
---@return boolean
function Scene.UIButton(text) end
function Scene.UIEnd() end
function Scene.RestartGame() end

Log = {}

---@param msg string
function Log.Info(msg) end
---@param msg string
function Log.Warn(msg) end
---@param msg string
function Log.Error(msg) end

HUD = {}

---@param size number
---@param color vec3
function HUD.DrawCrosshair(size, color) end
---@param x number
---@param y number
---@param text string
---@param color vec3
function HUD.DrawText(x, y, text, color) end
---@param x number
---@param y number
---@param w number
---@param h number
---@param color vec3
function HUD.DrawRect(x, y, w, h, color) end

-- ============================================================================
-- INPUTS & GLOBAIS
-- ============================================================================

---@param color vec3
function SetBGColor(color) end
---@param hide boolean
function SetHideCursor(hide) end
---@param scancode Key
---@return boolean
function IsKeyPressed(scancode) end
---@param button Mouse
---@return boolean
function IsMousePressed(button) end

---@enum Key
Key = {
    W = 0, A = 0, S = 0, D = 0,
    Q = 0, E = 0, R = 0, F = 0,
    Space = 0, Shift = 0, Ctrl = 0, Tab = 0, Escape = 0,
    Up = 0, Down = 0, Left = 0, Right = 0
}

---@enum Mouse
Mouse = {
    Left = 1,
    Middle = 2,
    Right = 3
}

---@param path string
---@param volume? number
function PlaySound(path, volume) end

---@param minVal number
---@param maxVal number
---@return number
function rand_range(minVal, maxVal) end
