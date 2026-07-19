import urllib.request
import urllib.error
import concurrent.futures
import time
import sys

URL = "http://localhost:8080/"
TOTAL_REQUESTS = 1000
CONCURRENCY = 200 # Higher than our QUEUE_SIZE (100) + THREAD_POOL_SIZE (20) to test the limits

def send_request(req_id):
    start = time.time()
    try:
        req = urllib.request.Request(URL, headers={'User-Agent': f'LoadTester-{req_id}'})
        # Set a timeout so threads don't hang forever if the server drops them
        with urllib.request.urlopen(req, timeout=5) as response:
            status = response.status
            response.read() # Read the body
        end = time.time()
        return (True, status, end - start)
    except urllib.error.HTTPError as e:
        end = time.time()
        return (False, e.code, end - start)
    except Exception as e:
        end = time.time()
        return (False, str(e), end - start)

def main():
    print(f"Starting load test on {URL}")
    print(f"Total Requests: {TOTAL_REQUESTS}")
    print(f"Concurrency: {CONCURRENCY}")
    print("Sending requests...\n")
    
    start_time = time.time()
    success_count = 0
    fail_count = 0
    errors = {}
    
    # Use a ThreadPoolExecutor to send requests concurrently
    with concurrent.futures.ThreadPoolExecutor(max_workers=CONCURRENCY) as executor:
        futures = [executor.submit(send_request, i) for i in range(TOTAL_REQUESTS)]
        
        # Process results as they complete
        for future in concurrent.futures.as_completed(futures):
            success, status, duration = future.result()
            if success and status == 200:
                success_count += 1
            else:
                fail_count += 1
                # Keep track of error types
                err_key = str(status)
                errors[err_key] = errors.get(err_key, 0) + 1
                
    end_time = time.time()
    total_time = end_time - start_time
    
    print("--- Load Test Results ---")
    print(f"Total Time Taken:      {total_time:.2f} seconds")
    print(f"Successful Requests:   {success_count}")
    print(f"Failed Requests:       {fail_count}")
    if total_time > 0:
        print(f"Requests Per Second:   {TOTAL_REQUESTS / total_time:.2f} req/s")
        
    if fail_count > 0:
        print("\nErrors encountered:")
        for err, count in errors.items():
            print(f"- {err}: {count} times")

if __name__ == "__main__":
    main()
