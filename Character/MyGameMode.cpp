#include "MyGame/Character/MyGameMode.h"

#include "GameFramework/PlayerController.h"
#include "MyGame/Character/MyGASPCharacter.h"

AMyGameMode::AMyGameMode()
{
	// Keep controller generic so ThirdPerson-based PlayerController blueprints work without C++ coupling.
	PlayerControllerClass = APlayerController::StaticClass();
	DefaultPawnClass = AMyGASPCharacter::StaticClass();
}
