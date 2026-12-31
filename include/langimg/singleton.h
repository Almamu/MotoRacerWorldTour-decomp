#ifndef LANGIMG_SINGLETON_H
#define LANGIMG_SINGLETON_H

// The one instance of a class: `Singleton<SkidMarks>::Get()` is the level's
// skid mark pool. The class keeps its instance as its own private static
// member `s_instance` (defined where the game has it, docs/data_map.md) and
// makes this template its friend:
//
//   struct SkidMarks {
//     ...
//   private:
//     friend struct Singleton<SkidMarks>;
//     static SkidMarks *s_instance;
//   };
//
// Not a base class: GCC 2.91 has no empty-base optimisation, and an empty base
// would take the first word of classes laid over the game's data (#1887).
template <class T> struct Singleton {
  static T *Get() { return T::s_instance; }
};

#endif
