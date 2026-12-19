# Unknowns

- Stateful bank selection through helper calls is not yet modeled.
- Most recovered instruction ranges are not yet split into named routines.
- Remaining raw gaps can be code, jump/pointer tables, strings, graphics, or
  other data. Byte identity alone cannot distinguish them.
- Bank `$1f` contains version-dependent address shifts; every further old-map
  transfer needs a fresh 9.4.2 anchor.
