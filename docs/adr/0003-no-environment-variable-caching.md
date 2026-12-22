# Read environment variables on every lookup

The process environment can change outside Nexus, so Nexus cannot reliably
invalidate cached values. `nexus_environment_variable_get` reads the
current value each time. Callers that can tolerate stale values may cache
them under their own invalidation policy.
