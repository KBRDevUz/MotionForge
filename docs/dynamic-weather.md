# Retired Dynamic Weather

The independent MotionForge weather particle implementation has been removed from rendering. Legacy weather values in existing projects remain serializable, but weather passes do not allocate particle types, emitters or geometry. Existing authored timeline particles and .miparticles assets remain unchanged. Native SDK 6 plugins can create approved editable emitters without replacing the GPU backend. See [editor integration map](editor-integration-map.md).
