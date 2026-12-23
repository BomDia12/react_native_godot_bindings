export function unsupported(operation: string): never {
  throw Object.assign(new Error(operation + ' is not supported on the Godot platform.'), {code: 'E_UNSUPPORTED', operation});
}
