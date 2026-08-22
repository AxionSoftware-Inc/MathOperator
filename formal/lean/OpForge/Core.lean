namespace OpForge

def idFn {α : Type} (x : α) : α := x

def Injective {α β : Type} (f : α → β) : Prop := ∀ ⦃x y⦄, f x = f y → x = y

def Surjective {α β : Type} (f : α → β) : Prop := ∀ y, ∃ x, f x = y

def Bijective {α β : Type} (f : α → β) : Prop := Injective f ∧ Surjective f

theorem composition_associativity {α β γ δ : Type} (a : α → β) (b : β → γ) (c : γ → δ) :
    c ∘ (b ∘ a) = (c ∘ b) ∘ a := by
  funext x
  rfl

theorem composition_defined {α β γ : Type} (a : α → β) (b : β → γ) :
    ∃ h : α → γ, h = b ∘ a := by
  exact ⟨b ∘ a, rfl⟩

theorem identity_left {α β : Type} (f : α → β) : (idFn ∘ f) = f := by
  funext x
  rfl

theorem identity_right {α β : Type} (f : α → β) : (f ∘ idFn) = f := by
  funext x
  rfl

structure LinearOperator (α β : Type) [Zero α] [Zero β] [Add α] [Add β] where
  toFun : α → β
  map_zero : toFun 0 = 0
  map_add : ∀ x y, toFun (x + y) = toFun x + toFun y

namespace LinearOperator

def comp {α β γ : Type} [Zero α] [Zero β] [Zero γ] [Add α] [Add β] [Add γ]
    (g : LinearOperator β γ) (f : LinearOperator α β) : LinearOperator α γ where
  toFun := g.toFun ∘ f.toFun
  map_zero := by simp [f.map_zero, g.map_zero]
  map_add := by
    intro x y
    simp [f.map_add, g.map_add]

def comp_linear {α β γ : Type} [Zero α] [Zero β] [Zero γ] [Add α] [Add β] [Add γ]
    (g : LinearOperator β γ) (f : LinearOperator α β) :
    LinearOperator α γ := by
  exact comp g f

end LinearOperator

theorem bijective_comp {α β γ : Type} {f : α → β} {g : β → γ}
    (hf : Bijective f) (hg : Bijective g) : Bijective (g ∘ f) := by
  constructor
  · intro x y hxy
    apply hf.1
    apply hg.1
    exact hxy
  · intro z
    obtain ⟨y, hy⟩ := hg.2 z
    obtain ⟨x, hx⟩ := hf.2 y
    refine ⟨x, ?_⟩
    change g (f x) = z
    rw [hx, hy]

def productMap {α β γ δ : Type} (f : α → β) (g : γ → δ) : α × γ → β × δ :=
  fun pair => (f pair.1, g pair.2)

theorem product_map_defined {α β γ δ : Type} (f : α → β) (g : γ → δ) :
    ∃ h : α × γ → β × δ, h = productMap f g := by
  exact ⟨productMap f g, rfl⟩

def restrictionMap {α β γ : Type} (inclusion : α → β) (f : β → γ) : α → γ :=
  f ∘ inclusion

theorem restriction_defined {α β γ : Type} (inclusion : α → β) (f : β → γ) :
    ∃ h : α → γ, h = restrictionMap inclusion f := by
  exact ⟨restrictionMap inclusion f, rfl⟩

theorem indexed_successor_defined {α β : Type} (next : α → β) :
    ∃ h : α → β, h = next := by
  exact ⟨next, rfl⟩

theorem bijective_from_two_sided_inverse {α β : Type} (f : α → β) (g : β → α)
    (left_inverse : g ∘ f = idFn)
    (right_inverse : f ∘ g = idFn) :
    Bijective f := by
  constructor
  · intro x y hxy
    have hxy' : g (f x) = g (f y) := congrArg g hxy
    calc
      x = g (f x) := by simpa [Function.comp_def, idFn] using (congrFun left_inverse x).symm
      _ = g (f y) := hxy'
      _ = y := by simpa [Function.comp_def, idFn] using congrFun left_inverse y
  · intro y
    exact ⟨g y, by
      have := congrFun right_inverse y
      simpa [Function.comp_def, idFn] using this⟩

end OpForge
