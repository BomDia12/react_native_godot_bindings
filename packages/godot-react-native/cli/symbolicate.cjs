'use strict';

const fs = require('fs');
const path = require('path');

// A frame as the runtime logs it, from JavaScript or from bytecode, where the
// line is the segment ID plus one, which builds leave at 0.
const FRAME = /^(\s*at )(.+?) \((?:address at )?(.+?):(\d+):(\d+)\)$/;

// The source map metro-symbolicate reads with, which is Metro's own.
function sourceMapConsumer() {
  const symbolicate = path.dirname(require.resolve('metro-symbolicate/package.json'));
  return require(require.resolve('source-map', {paths: [symbolicate]})).SourceMapConsumer;
}

// Rewrites each stack frame whose file has a build output in p_directory as its
// source position, through the map beside that output: the bundle's or a
// segment's. Frames count columns, and bytecode offsets, from 0.
function symbolicateLog(text, directory) {
  const {createContext} = require('metro-symbolicate/private/Symbolication');
  const SourceMapConsumer = sourceMapConsumer();
  const contexts = new Map();
  const contextFor = file => {
    if (!contexts.has(file)) {
      const map = file + '.map';
      contexts.set(file, fs.existsSync(file) && fs.existsSync(map) ? createContext(SourceMapConsumer, fs.readFileSync(map, 'utf8'), {inputColumnStart: 0}) : null);
    }
    return contexts.get(file);
  };
  return text
    .split(/\r?\n/)
    .map(line => {
      const frame = FRAME.exec(line);
      const output = frame && path.join(directory, path.basename(frame[3]));
      const context = output && contextFor(output);
      if (!context) {
        return line;
      }
      const [, prefix, name, , lineNumber, column] = frame;
      const position = context.getOriginalPositionFor(Number(lineNumber), Number(column));
      if (position.source == null) {
        return line;
      }
      return `${prefix}${position.name ?? name} (${position.source}:${position.line}:${position.column + 1})`;
    })
    .join('\n');
}

module.exports = {symbolicateLog};
