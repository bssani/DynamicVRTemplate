#include "Cars/DvtCarSelection.h"
#include "Cars/DvtStaticCarSet.h"
#include "Drive/DvtVehicle.h"
#include "EngineUtils.h"

AActor* IDvtCarSelection::FindSingleSource(UWorld* World)
{
    if (!World) { return nullptr; }
    AActor* Source = nullptr;
    for (UClass* Class : {ADvtVehicle::StaticClass(), ADvtStaticCarSet::StaticClass()})
    {
        for (TActorIterator<AActor> It(World, Class); It; ++It)
        {
            if (Source) { return nullptr; }
            Source = *It;
        }
    }
    return Source;
}
