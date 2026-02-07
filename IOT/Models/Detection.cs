namespace IOT.Models
{
    public class Detection
    {
        public int Id { get; set; }
        public DateTime DetectedAt { get; set; }
        public string ImagePath { get; set; }
        public string DeviceIp { get; set; }
    }
}
