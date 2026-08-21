import Lake
open Lake DSL

package «opforge_formal» where
  version := v!"0.1.0"

@[default_target]
lean_lib OpForge where
  roots := #[`OpForge.Core]
