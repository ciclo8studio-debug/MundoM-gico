# Abre el proyecto nuevo MundoMagico2 en modo liviano (Iris Plus), con servidor MCP y cultura en ingles (DSL de Blueprints).
$p = 'C:\Users\pansh\Documents\Unreal Projects\MundoMagico2\MundoMagico2.uproject'
$cv = @(
  'r.Shadow.Virtual.Enable=0',
  'r.DynamicGlobalIlluminationMethod=0',
  'r.ReflectionMethod=2',
  'r.Lumen.DiffuseIndirect.Allow=0',
  'r.Lumen.Reflections.Allow=0'
) -join ','
$a = @("`"$p`"", '-dx11', '-culture=en', '-ModelContextProtocolStartServer', "-dpcvars=$cv")
Start-Process 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $a
