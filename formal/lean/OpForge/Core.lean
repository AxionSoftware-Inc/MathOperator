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
