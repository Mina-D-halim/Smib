namespace SmibConfigTool.Models;

public sealed class ApplicationSetup
{
    public string Mode { get; set; } = "SAS client";
    public bool CoinInvertPulse { get; set; } = true;
    public bool CoinInvertInhibit { get; set; } = true;
    public int CoinPulseTimeMs { get; set; } = 1000;
    public int CoinPauseTimeMs { get; set; } = 1000;
    public int CoinPauseCost { get; set; } = 1000;
    public bool HopperInvertPulse { get; set; }
    public bool HopperInvertInhibit { get; set; } = true;
    public int HopperPulseTimeMs { get; set; } = 1000;
    public int HopperPauseTimeMs { get; set; } = 1000;
    public int HopperPauseCost { get; set; } = 1000;
}
