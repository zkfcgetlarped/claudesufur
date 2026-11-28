# Max Authority – live pointer recipe

The Max Authority toggle calls `RobberAuthorityModel::set_Points` but needs
a live pointer to the model object.  The dump shows the chain:

```
BecomeRobberInputUpdater
  +0x10  _battleEntitiesModel  (IBattleEntitiesModel*)
```

`IBattleEntitiesModel` is an interface.  To reach `RobberAuthorityModel`:

1. In ReClass, follow `BecomeRobberInputUpdater._battleEntitiesModel`.
2. The concrete type is `BattleEntitiesModel`.  Its field layout is not
   directly in the dump because it's constructed with a huge ctor
   (`BattleEntitiesModel(…, DirtyCashModel laptopDirtyCashModel)` at
   `0x180915CE0`).  Dump the struct in ReClass and look for a field that
   holds a `PlayerBattleModel` pointer — the ctor takes `PlayerBattleModel`.
3. From `PlayerBattleModel`, grep the dump for
   `PlayerEntityModel` or `PlayerClientModel`:
   - `PlayerClientModel` has `RobberAuthorityModel RobberAuthorityModel`
     property getter at `0x18093B590`.
   - `PlayerEntityModel` has getter at `0x18093B590` as well (same getter).
4. So: `BattleEntitiesModel → PlayerBattleModel → PlayerEntityModel/ClientModel → RobberAuthorityModel`.
5. All intermediate field offsets need to be read from a live ReClass dump;
   they are not in the il2cpp.cs output because these fields are stored
   as interface references without offset annotations.

**Shortcut**: in the hook for `BecomeRobberInputUpdater::Update`, `self`
is the updater.  At `self+0x10` you have the battle entities pointer.
Attach ReClass to Sulfur.exe, navigate to that address, and read the
vtable pointer to identify the concrete type, then walk the fields until
you see the `_points` PrimitiveData<int> whose value matches your
in-game authority display.  Record those offsets and add them to
`config.hpp` as `OFF_BattleEntitiesModel__playerBattle`, etc.

Once you have a live `RobberAuthorityModel*`, the write path is:
```cpp
// option A – call the setter (keeps Changed delegates firing)
g_fpSetPoints(authorityModel, maxPoints);

// option B – write the PrimitiveData<int>._value directly (silent)
auto* pointsData = *reinterpret_cast<void**>(
    reinterpret_cast<uintptr_t>(authorityModel) + OFF_RobberAuthorityModel__points);
*reinterpret_cast<int*>(
    reinterpret_cast<uintptr_t>(pointsData) + OFF_PrimitiveData_int__value) = maxPoints;
```
Both VAs and field offsets for option A are already in `config.hpp`.
Only the intermediate chain offsets are missing.
