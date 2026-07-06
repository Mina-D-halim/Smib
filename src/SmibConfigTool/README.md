# SMIB Config Tool

C# WinForms desktop utility for the STM32F407 SMIB project.

## Current phase

- UDP browse/search on port 30624.
- TCP command path on port 30625.
- Device grid matching the original utility columns.
- Right click commands matching the observed menu.
- Network setup dialog.
- Application setup dialog.
- Firmware update is a planned placeholder until the real command flow is captured.

## Run

From the project root:

```bat
run-smib-config-tool.bat
```

Or directly:

```bat
dotnet run --project "src\SmibConfigTool\SmibConfigTool.csproj"
```

## Notes

If no UDP board responds yet, keep `Add simulator sample when no UDP response` checked. This adds a local test row so the UI flow can be tested before Ethernet firmware is ready.
