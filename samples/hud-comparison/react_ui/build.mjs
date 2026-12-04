import { build } from 'esbuild';

// godot-react-ui's own bundle settings (its scripts/build.mjs), with the
// automatic JSX runtime its tsconfig.json selects.
await build({
  absWorkingDir: import.meta.dirname,
  entryPoints: ['hud.ts'],
  outfile: '../.godot/GodotJS/react_ui/hud.js',
  bundle: true,
  platform: 'neutral',
  target: 'es2022',
  format: 'cjs',
  jsx: 'automatic',
  mainFields: ['module', 'main'],
  external: ['godot', 'godot.lib.api', 'godot.annotations', 'godot-jsb'],
  define: { 'process.env.NODE_ENV': '"production"' },
});
