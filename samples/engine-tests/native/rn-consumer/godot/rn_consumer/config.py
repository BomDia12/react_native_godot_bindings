def can_build(env, platform):
    env.module_add_dependencies("rn_consumer", ["react_native_bindings", "rn_provider"])
    return True


def configure(env):
    pass
