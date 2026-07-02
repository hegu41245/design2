module rewrite_demo(input a, input b, input c, output y);
assign y = (a & b) | (a & ~b) | (a & c);
endmodule
