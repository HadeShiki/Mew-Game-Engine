use glam::{Mat3, Quat, Vec3};
use libc::{c_double, c_float, c_int, c_uint};
use std::sync::atomic::{AtomicBool, Ordering};

const MAX_ENTITIES: usize = 1_000_000;

#[repr(C)]
#[derive(Clone, Copy, Debug, PartialEq, Eq, Default)]
pub struct Entity {
    pub index: u32,
    pub generation: u32,
}

impl Entity {
    pub fn null() -> Self {
        Self {
            index: u32::MAX,
            generation: u32::MAX,
        }
    }

    pub fn is_null(self) -> bool {
        self.index == u32::MAX
    }
}

struct Pool<T: Clone + Default> {
    data: Vec<Option<T>>,
    free: Vec<u32>,
    generations: Vec<u32>,
}

impl<T: Clone + Default> Pool<T> {
    fn new() -> Self {
        Self {
            data: Vec::with_capacity(4096),
            free: Vec::new(),
            generations: Vec::new(),
        }
    }

    fn alloc(&mut self, value: T) -> (u32, u32) {
        if let Some(slot) = self.free.pop() {
            let r#gen = self.generations[slot as usize];
            self.data[slot as usize] = Some(value);
            (slot, r#gen)
        } else {
            let slot = self.data.len() as u32;
            self.data.push(Some(value));
            self.generations.push(0);
            (slot, 0)
        }
    }

    fn free_slot(&mut self, index: u32) {
        if let Some(slot) = self.data.get_mut(index as usize) {
            slot.take();
            if let Some(g) = self.generations.get_mut(index as usize) {
                *g += 1;
            }
            self.free.push(index);
        }
    }

    fn get(&self, index: u32) -> Option<&T> {
        self.data.get(index as usize)?.as_ref()
    }

    fn get_mut(&mut self, index: u32) -> Option<&mut T> {
        self.data.get_mut(index as usize)?.as_mut()
    }

    fn set(&mut self, index: u32, value: T) {
        if let Some(slot) = self.data.get_mut(index as usize) {
            *slot = Some(value);
        }
    }
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default)]
pub struct Transform {
    pub position: Vec3,
    pub rotation: Quat,
    pub scale: Vec3,
    pub local: Mat3,
    pub world: Mat3,
    pub dirty: u8,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default)]
pub struct Hierarchy {
    pub parent: u32,
    pub first_child: u32,
    pub next_sibling: u32,
    pub prev_sibling: u32,
}

#[repr(C)]
#[derive(Clone, Copy, Debug, Default)]
pub struct Name {
    pub hash: u64,
}

pub struct World {
    entities: Pool<Entity>,
    transforms: Pool<Transform>,
    hierarchies: Pool<Hierarchy>,
    names: Pool<Name>,
    alive_count: u32,
}

impl World {
    pub fn new() -> Self {
        Self {
            entities: Pool::new(),
            transforms: Pool::new(),
            hierarchies: Pool::new(),
            names: Pool::new(),
            alive_count: 0,
        }
    }

    pub fn create_entity(&mut self) -> Entity {
        let (index, generation) = self.entities.alloc(Entity::null());
        let entity = Entity { index, generation };
        self.entities.set(index, entity);

        self.transforms.alloc(Transform::default());
        self.hierarchies.alloc(Hierarchy::default());

        self.alive_count += 1;
        entity
    }

    pub fn destroy_entity(&mut self, entity: Entity) {
        if entity.index >= self.entities.data.len() as u32 {
            return;
        }
        if !self.is_alive(entity) {
            return;
        }

        self.entities.free_slot(entity.index);
        self.transforms.free_slot(entity.index);
        self.hierarchies.free_slot(entity.index);
        self.names.free_slot(entity.index);

        self.alive_count -= 1;
    }

    pub fn is_alive(&self, entity: Entity) -> bool {
        if entity.index >= self.entities.data.len() as u32 {
            return false;
        }
        match self.entities.get(entity.index) {
            Some(stored) => *stored == entity,
            None => false,
        }
    }

    pub fn set_transform(&mut self, entity: Entity, pos: Vec3, rot: Quat, scale: Vec3) {
        if !self.is_alive(entity) {
            return;
        }
        let t = self.transforms.get_mut(entity.index).unwrap();
        t.position = pos;
        t.rotation = rot;
        t.scale = scale;
        t.dirty = 1;
        self.mark_dirty_children(entity.index);
    }

    fn mark_dirty_children(&mut self, index: u32) {
        let h = match self.hierarchies.get(index) {
            Some(h) => *h,
            None => return,
        };

        let mut child = h.first_child;
        while child != u32::MAX {
            if let Some(t) = self.transforms.get_mut(child) {
                t.dirty = 1;
            }
            let next = self
                .hierarchies
                .get(child)
                .map(|h| h.next_sibling)
                .unwrap_or(u32::MAX);
            child = next;
        }
    }

    pub fn set_parent(&mut self, child: Entity, parent: Option<Entity>) {
        if !self.is_alive(child) {
            return;
        }

        let ci = child.index;
        let old_parent;
        let old_prev;
        let old_next;
        {
            let old_h = self.hierarchies.get(ci).unwrap();
            old_parent = old_h.parent;
            old_prev = old_h.prev_sibling;
            old_next = old_h.next_sibling;
        }

        if old_prev != u32::MAX {
            if let Some(ph) = self.hierarchies.get_mut(old_prev) {
                ph.next_sibling = old_next;
            }
        }
        if old_next != u32::MAX {
            if let Some(ph) = self.hierarchies.get_mut(old_next) {
                ph.prev_sibling = old_prev;
            }
        }
        if old_parent != u32::MAX {
            if let Some(ph) = self.hierarchies.get_mut(old_parent) {
                if ph.first_child == ci {
                    ph.first_child = old_next;
                }
            }
        }

        let new_parent_index = parent.map(|p| p.index).unwrap_or(u32::MAX);

        if let Some(new_h) = self.hierarchies.get_mut(ci) {
            new_h.parent = new_parent_index;
            new_h.prev_sibling = u32::MAX;
            new_h.next_sibling = u32::MAX;
        }

        if new_parent_index != u32::MAX {
            if let Some(nh) = self.hierarchies.get_mut(new_parent_index) {
                let old_first = nh.first_child;
                nh.first_child = ci;

                if let Some(ch) = self.hierarchies.get_mut(ci) {
                    ch.next_sibling = old_first;
                }

                if old_first != u32::MAX {
                    if let Some(ofh) = self.hierarchies.get_mut(old_first) {
                        ofh.prev_sibling = ci;
                    }
                }
            }
        }

        if let Some(t) = self.transforms.get_mut(ci) {
            t.dirty = 1;
        }
    }

    pub fn update_transforms(&mut self) {
        let len = self.transforms.data.len() as u32;
        for i in 0..len {
            if self.transforms.data[i as usize].is_none() {
                continue;
            }
            let h = match self.hierarchies.data[i as usize] {
                Some(ref h) => *h,
                None => continue,
            };
            if h.parent == u32::MAX {
                self.compute_local(i);
                self.compute_world(i);
            }
        }

        for i in 0..len {
            if self.transforms.data[i as usize].is_none() {
                continue;
            }
            let h = match self.hierarchies.data[i as usize] {
                Some(ref h) => *h,
                None => continue,
            };
            if h.parent != u32::MAX {
                self.compute_local(i);
                self.compute_world(i);
            }
        }
    }

    fn compute_local(&mut self, index: u32) {
        let t = match self.transforms.get_mut(index) {
            Some(t) => t,
            None => return,
        };
        if t.dirty == 0 {
            return;
        }
        let rot = t.rotation;
        let scale = t.scale;
        let q_mat = Mat3::from_quat(rot);
        let s_mat = Mat3::from_cols(
            glam::Vec3::new(scale.x, 0.0, 0.0),
            glam::Vec3::new(0.0, scale.y, 0.0),
            glam::Vec3::new(0.0, 0.0, scale.z),
        );
        t.local = s_mat * q_mat;
        t.dirty = 0;
    }

    fn compute_world(&mut self, index: u32) {
        let local = match self.transforms.get(index) {
            Some(t) => t.local,
            None => return,
        };

        let h = match self.hierarchies.get(index) {
            Some(h) => *h,
            None => return,
        };

        let world = if h.parent == u32::MAX {
            local
        } else {
            match self.transforms.get(h.parent) {
                Some(parent_t) => parent_t.world * local,
                None => local,
            }
        };

        if let Some(t) = self.transforms.get_mut(index) {
            t.world = world;
        }
    }

    pub fn get_world_matrix(&self, entity: Entity) -> Option<Mat3> {
        if !self.is_alive(entity) {
            return None;
        }
        self.transforms.get(entity.index).map(|t| t.world)
    }

    pub fn alive_count(&self) -> u32 {
        self.alive_count
    }

    pub fn for_each_transform<F>(&self, mut f: F)
    where
        F: FnMut(u32, &Transform),
    {
        for (i, opt) in self.transforms.data.iter().enumerate() {
            if let Some(t) = opt {
                f(i as u32, t);
            }
        }
    }
}

static mut WORLD: *mut World = std::ptr::null_mut();
static INITIALIZED: AtomicBool = AtomicBool::new(false);

fn ensure_world() {
    if !INITIALIZED.load(Ordering::Relaxed) {
        unsafe {
            if WORLD.is_null() {
                WORLD = Box::into_raw(Box::new(World::new()));
            }
            INITIALIZED.store(true, Ordering::Relaxed);
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_init(_width: u32, _height: u32) {
    ensure_world();
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_create_entity() -> c_uint {
    ensure_world();
    unsafe {
        let e = (*WORLD).create_entity();
        e.index
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_destroy_entity(id: c_uint) {
    ensure_world();
    unsafe {
        let w = &mut *WORLD;
        if let Some(stored) = w.entities.get(id) {
            w.destroy_entity(*stored);
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_set_transform(
    id: c_uint,
    x: c_float,
    y: c_float,
    z: c_float,
    qx: c_float,
    qy: c_float,
    qz: c_float,
    qw: c_float,
    sx: c_float,
    sy: c_float,
    sz: c_float,
) {
    ensure_world();
    unsafe {
        let w = &mut *WORLD;
        if let Some(entity) = w.entities.get(id) {
            w.set_transform(
                *entity,
                Vec3::new(x, y, z),
                Quat::from_xyzw(qx, qy, qz, qw).normalize(),
                Vec3::new(sx, sy, sz),
            );
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_set_parent(child: c_uint, parent: c_uint, parent_valid: c_int) {
    ensure_world();
    unsafe {
        let w = &mut *WORLD;
        let p = if parent_valid != 0 {
            Some(Entity { index: parent, generation: 0 })
        } else {
            None
        };
        if let Some(c) = w.entities.get(child) {
            w.set_parent(*c, p);
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_update(_dt: c_double) {
    ensure_world();
    unsafe {
        (*WORLD).update_transforms();
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_alive_count() -> c_uint {
    ensure_world();
    unsafe { (*WORLD).alive_count() }
}

#[repr(C)]
#[derive(Clone, Copy)]
pub struct TransformOutput {
    pub index: c_uint,
    pub world_m00: c_float,
    pub world_m01: c_float,
    pub world_m02: c_float,
    pub world_m10: c_float,
    pub world_m11: c_float,
    pub world_m12: c_float,
    pub world_m20: c_float,
    pub world_m21: c_float,
    pub world_m22: c_float,
    pub position_x: c_float,
    pub position_y: c_float,
    pub position_z: c_float,
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_copy_transforms(out: *mut TransformOutput, max_count: c_uint) -> c_uint {
    ensure_world();
    unsafe {
        let w = &*WORLD;
        let mut count: c_uint = 0;
        w.for_each_transform(|index, t| {
            if count >= max_count {
                return;
            }
            let m = t.world;
            let cols = m.to_cols_array();
            *out.add(count as usize) = TransformOutput {
                index,
                world_m00: cols[0],
                world_m01: cols[1],
                world_m02: cols[2],
                world_m10: cols[3],
                world_m11: cols[4],
                world_m12: cols[5],
                world_m20: cols[6],
                world_m21: cols[7],
                world_m22: cols[8],
                position_x: t.position.x,
                position_y: t.position.y,
                position_z: t.position.z,
            };
            count += 1;
        });
        count
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn backend_shutdown() {
    unsafe {
        if !WORLD.is_null() {
            let _ = Box::from_raw(WORLD);
            WORLD = std::ptr::null_mut();
            INITIALIZED.store(false, Ordering::Relaxed);
        }
    }
}
