#ifndef BEHAVIOUR_H
#define BEHAVIOUR_H

#include <Arduino.h>

#define SMILEYS_PER_SURPRISE 5
#define CHILD_COUNT 2

struct ChildBehaviour {
  String name;
  // Index de la lettre portant un accent aigu, -1 si le prenom n'en a pas.
  // Les fontes embarquees sont limitees a l'ASCII, l'accent est donc dessine a la main.
  int accentIndex;
  int smileys;
  int surprises;
};

struct Behaviour {
  ChildBehaviour children[CHILD_COUNT];
};

class BehaviourService {
public:
  static Behaviour get();
private:
  static ChildBehaviour getChild(String name, int accentIndex, String slug);
  static int getCounter(String entityName);
};

#endif
