#include <Arduino.h>

#include "behaviour.h"
#include "home-assistant.h"

Behaviour BehaviourService::get() {
  return {
    {
      getChild("Lea", 1, "lea"),
      getChild("Alice", -1, "alice")
    }
  };
}

ChildBehaviour BehaviourService::getChild(String name, int accentIndex, String slug) {
  String smileysEntity;
  smileysEntity += F("counter.smileys_");
  smileysEntity += slug;

  String surprisesEntity;
  surprisesEntity += F("counter.surprises_");
  surprisesEntity += slug;

  int smileys = getCounter(smileysEntity);

  // Le compteur peut etre remis a zero a chaque surprise ou rester cumulatif :
  // on n'affiche que la progression vers la prochaine surprise.
  if (smileys > SMILEYS_PER_SURPRISE) {
    smileys = smileys % SMILEYS_PER_SURPRISE;
  }

  return {
    name,
    accentIndex,
    smileys,
    getCounter(surprisesEntity)
  };
}

int BehaviourService::getCounter(String entityName) {
  String state = HomeAssistant::getEntityState(entityName);
  int counter = state.toInt();

  if (counter < 0) {
    return 0;
  }

  return counter;
}
