def can_build(env, platform):
    env.module_add_dependencies("rn_provider", ["react_native_bindings"])
    return True


def configure(env):
    pass
