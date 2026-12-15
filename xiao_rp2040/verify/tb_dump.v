`timescale 1ns/1ps
module tb_dump;
  reg clk = 0, rst_n = 0;
  wire [7:0] uo;
  tt_um_XmasTree_MaligayangPasko dut(.ui_in(8'd0), .uo_out(uo), .uio_in(8'd0),
    .uio_out(), .uio_oe(), .ena(1'b1), .clk(clk), .rst_n(rst_n));
  always #5 clk = ~clk;

  reg [7:0] img [0:640*480-1];
  reg [9:0] px_prev, py_prev; reg act_prev;
  integer fd, k, n, x, y;
  integer targets [0:11];
  reg [8:0] f;
  reg [8*24-1:0] name;

  always @(negedge clk) begin
    if (act_prev && px_prev < 640 && py_prev < 480)
      img[py_prev*640 + px_prev] = {2'b00, dut.R, dut.G, dut.B};
    px_prev  = dut.pix_x;
    py_prev  = dut.pix_y;
    act_prev = dut.video_active;
  end

  task wait_pos(input integer vp, input integer hp);
    begin
      @(negedge clk);
      while (!(dut.hvsync_gen.vpos == vp && dut.hvsync_gen.hpos == hp)) @(negedge clk);
    end
  endtask

  initial begin
    targets[0]=0; targets[1]=1; targets[2]=15; targets[3]=16; targets[4]=33; targets[5]=48;
    targets[6]=77; targets[7]=100; targets[8]=255; targets[9]=300; targets[10]=421; targets[11]=511;
    repeat (4) @(posedge clk);
    rst_n = 1;
    for (k = 0; k < 12; k = k + 1) begin
      wait_pos(500, 0);
      dut.frame = targets[k];
      wait_pos(485, 0);
      $sformat(name, "ref_%0d.bin", targets[k]);
      fd = $fopen(name, "wb");
      for (n = 0; n < 640*480; n = n + 1) $fwrite(fd, "%c", img[n]);
      $fclose(fd);
    end
    $finish;
  end
endmodule
