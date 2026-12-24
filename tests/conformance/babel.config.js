const REMOTE_IMAGE = /^https:\/\/\S+\.(?:png|jpg|gif|ico)(?:&(.*))?$/;

// Upstream's examples load images from the internet. Here they come from the
// test's own server, whose address the smoke sets before it mounts an example.
function localImages({types: t}) {
  const host = () => t.memberExpression(t.identifier('globalThis'), t.identifier('__remoteImages'));
  return {
    visitor: {
      StringLiteral(path) {
        if (REMOTE_IMAGE.test(path.node.value)) {
          path.replaceWith(host());
        }
      },
      TemplateLiteral(path) {
        const [first] = path.node.quasis;
        const match = REMOTE_IMAGE.exec(first.value.raw);
        if (match) {
          first.value = {raw: `?${match[1] ?? ''}`, cooked: `?${match[1] ?? ''}`};
          path.replaceWith(t.binaryExpression('+', host(), path.node));
        }
      },
    },
  };
}

module.exports = {
  presets: ['godot-react-native/babel'],
  overrides: [{test: /\/rn-tester\//, plugins: [localImages]}],
};
