// JSX automatic-runtime shim.
// Babel's automatic runtime compiles JSX to `import { jsx } from "react/jsx-runtime"`,
// but we load React as a UMD global (no bundler / no real module named react/jsx-runtime).
// This file re-implements that runtime on top of the global React and is wired in via the
// import map in index.html, mapped for both react/jsx-runtime and react/jsx-dev-runtime.
const React = globalThis.React;

export const Fragment = React.Fragment;

function jsx(type, config, maybeKey) {
  const props = Object.assign({}, config);
  const children = props.children;
  delete props.children;
  if (maybeKey !== undefined) props.key = maybeKey;
  if (children === undefined) return React.createElement(type, props);
  if (Array.isArray(children)) return React.createElement(type, props, ...children);
  return React.createElement(type, props, children);
}

// jsx, jsxs (static children) and jsxDEV all funnel through the same builder.
// jsxDEV's extra args (source, self, isStaticChildren) aren't needed for rendering.
export { jsx, jsx as jsxs, jsx as jsxDEV };
