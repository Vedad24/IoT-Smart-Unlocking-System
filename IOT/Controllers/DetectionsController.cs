using IOT.Data;
using IOT.Models;
using Microsoft.AspNetCore.Mvc;

[ApiController]
[Route("api/detections")]
public class DetectionsController : ControllerBase
{
    private readonly AppDbContext _db;
    private readonly IWebHostEnvironment _env;

    public DetectionsController(AppDbContext db, IWebHostEnvironment env)
    {
        _db = db;
        _env = env;
    }

    [HttpPost("upload")]
    public async Task<IActionResult> Upload()
    {
        if (!Request.ContentType.Contains("image/jpeg"))
            return BadRequest("Invalid image");

        var projectRoot = _env.ContentRootPath; // this is always set
        var imagesDir = Path.Combine(projectRoot, "UploadedImages");
        Directory.CreateDirectory(imagesDir);

        var fileName = $"{Guid.NewGuid()}.jpg";
        var filePath = Path.Combine(imagesDir, fileName);

        using (var fs = new FileStream(filePath, FileMode.Create))
        {
            await Request.Body.CopyToAsync(fs);
        }

        var detection = new Detection
        {
            DetectedAt = DateTime.UtcNow,
            ImagePath = $"images/{fileName}",
            DeviceIp = HttpContext.Connection.RemoteIpAddress?.ToString()
        };

        _db.Detections.Add(detection);
        await _db.SaveChangesAsync();

        return Ok();
    }

    [HttpGet]
    public IActionResult GetAll()
    {
        return Ok(_db.Detections
            .OrderByDescending(d => d.DetectedAt)
            .ToList());
    }
}
