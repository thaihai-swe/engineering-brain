---
---
# use-case
> [!note]+ Background job
> - Event driven trigger
> - Schedule driven trigger
> 1. Count view (shared counter)
>     User ⇒ API ⇒ count database: Block I/O, performance
>     User ⇒ API ⇒ Event ⇒ Job Queue ⇒ Worker ⇒ Database: Non blocking IO 
>         Performance: dồn job
>         Busy I/O:  1000 view ⇒ 1000 update statement to database
>     User ⇒ API ⇒ Event ⇒ Job Queue ⇒ Worker ⇒Cache ⇒Worker ⇒ Database: Delay data
> 2. Send email
> ![](images/use-case-02.png)
>     Take time to process, hard to retry
> 
> ![](images/use-case-03.png)
> 
> Ở đây **scheduled job** sẽ không đảm nhận việc thực hiện nhiệm vụ nữa mà sẽ đóng vai trò là **người quản lý** - tạo task cho nhiều event worker chạy song song thông qua **Job queue**
> 
> Vấn đề đã giải quyết:
> 
> - **Scalable**: Chúng ta đã giải quyết được tính chất không scale được của **scheduled job** khi mà giờ đây nó chỉ đóng vai trò **tạo task** và **đẩy vào job queue** cho các event worker xử lý.
> - **Thời gian xử lý nhanh:**: Do có thể xử lý đồng thời qua các event worker nên thời gian xử lý tổng thể sẽ giảm xuống theo cấp số nhân
> - **Dễ dàng retry**: Việc xử lý lỗi giờ đây dễ dàng hơn rất nhiều vì từng job sẽ handle việc gửi email cho 1 user cụ thể. Do đó nếu có lỗi thì cũng không ảnh hưởng tới user khác. Ngoài ra từng job nhỏ còn tự retry được luôn mà không phải chạy lại toàn bộ từ đầu.

> [!note]+ Rate limitting
> [https://blog.bytebytego.com/p/rate-limiting-fundamentals](https://blog.bytebytego.com/p/rate-limiting-fundamentals)

> [!note]+ Write heavy app
> Thật ra cái mình muốn nói ở đây không phải cụ thể là những ứng dụng ghi log, mà là những ứng dụng có **data dạng log**, tức là dữ liệu dạng append-only (chỉ thêm không sửa), phát sinh từ các action của hệ thống. Những data này mình thường tự lưu bằng những cơ sở dữ liệu quen thuộc (để dễ bề tích hợp với business của mình) chứ không hay lưu vào những hệ thống chuyên log (có thể là chỉ có mình hay làm thế). Vì vậy nên việc đảm bảo ứng dụng chịu được tải thì cũng là vấn đề mà mình phải tự giải quyết.
> 
> Sync
> 
> Async
> 
> Wait for 100k records(keeps on memory before saving to database)
> 
> Queue does not help reduce workload to db
> ![](images/use-case-01.png)